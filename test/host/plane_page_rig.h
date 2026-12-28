/**
 * @file
 * @brief BATCH and RUNS posed state by state and read off the canvas: a text
 *        counts as shown where its own pixels stand in its own ink.
 *
 * On plane_screen_rig.h's glider with a servo at every position.  Nothing is
 * driven: a pose sets the state, the page is drawn once, and a finger goes
 * down and up without a frame between.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "plane_screen_rig.h"

#include "../../shared/ui/plane/plane_batch_int.h"
#include "servo_node_prep.h"
#include "servo_run.h"
#include "srv_bond.h"
#include "srvn_screen.h"
#include "ui_wrap.h"
#include "../../shared/ui/plane/plane_screen_test.h"

/** @brief The batch's right card, in the body. */
#define PG_CARD gfx_rect_make(PL_RX, PL_Y, PL_RW, PL_CH)
/** @brief The whole body, under the band. */
#define PG_ALL gfx_rect_make(0, 0, UI_PANEL_W, UI_PANEL_H - UI_BAND_H)

/** @brief What the page is of, for the line of a failure. */
static char pg_what[160];

/**
 * @brief Whether a text stands in a part of the panel: every pixel its glyphs
 *        fill has the ink, and none of the empty ones between.
 * @param box  The part of the panel.
 * @param text The text, one line.
 * @param f    Its face.
 * @param ink  Its colour.
 * @return true where it is found
 */
static inline bool pg_says(gfx_rect_t box, const char *text,
                           const gfx_font_t *f, gfx_color_t ink)
{
    static gfx_color_t px[UI_PANEL_W * 64];
    static struct { int16_t x, y; } on[UI_PANEL_W * 16], off[UI_PANEL_W * 64];
    const int w = gfx_text_width(f, text, 1), h = gfx_text_height(f, 1);
    if (w <= 0 || w > UI_PANEL_W || h > 64) {
        return false;
    }
    gfx_canvas_t m;
    memset(px, 0, sizeof(px));
    gfx_canvas_init(&m, px, w, h, w);
    gfx_text(&m, 0, 0, text, f, 0xFFFFu, 1);
    size_t n = 0u, k = 0u;
    for (int i = 0; i < w * h; ++i) {
        if (px[i] == 0xFFFFu && n < sizeof(on) / sizeof(on[0])) {
            on[n].x = (int16_t)(i % w);
            on[n++].y = (int16_t)(i / w);
        } else if (px[i] == 0u) {
            off[k].x = (int16_t)(i % w);
            off[k++].y = (int16_t)(i / w);
        }
    }
    for (int y = box.y; n > 0u && y + h <= box.y + box.h; ++y) {
        for (int x = box.x; x + w <= box.x + box.w; ++x) {
            const gfx_color_t *at = &g_cv.pixels[y * g_cv.stride + x];
            size_t i = 0u;
            while (i < n && at[on[i].y * g_cv.stride + on[i].x] == ink) {
                ++i;
            }
            size_t j = 0u;
            while (i == n && j < k
                   && at[off[j].y * g_cv.stride + off[j].x] != ink) {
                ++j;
            }
            if (i == n && j == k) {
                return true;
            }
        }
    }
    return false;
}

/** @brief pg_says() for a line in the label face.  @param text the line
 *  @param ink its colour  @return true where the card shows it */
static inline bool pg_line(const char *text, gfx_color_t ink)
{
    return pg_says(PG_CARD, text, UI_FONT_BAND, ink);
}

/** @brief The card's title tag.  @param title its words
 *  @return true where the card shows it */
static inline bool pg_tag(const char *title)
{
    return pg_says(PG_CARD, title, UI_FONT_LABEL, ui_fill_ink(UI_ACCENT));
}

/** @brief Whether each row of a broken text stands on the card.
 *  @param text the text  @param rows rows drawn at most  @param ink its
 *         colour  @return true for all of them */
static inline bool pg_para(const char *text, int rows, gfx_color_t ink)
{
    for (int i = 0; i < rows && *text != '\0'; ++i) {
        char row[128];
        const size_t n = ui_wrap_len(text, (PL_RW - 20) / 10);
        (void)snprintf(row, sizeof(row), "%.*s", (int)n, text);
        if (!pg_line(row, ink)) {
            return false;
        }
        text += n;
        text += (*text == ' ') ? 1 : 0;
    }
    return true;
}

/** @brief A line that has to be on the card, or must not be. */
#define PG_LINE(text, ink, want)                                              \
    do {                                                                      \
        if (pg_line((text), (ink)) != (want)) {                               \
            T_FAIL("%s: \"%s\" %s", pg_what, (text),                         \
                   (want) ? "missing" : "shown");                             \
        }                                                                     \
    } while (0)
/** @brief A text of several rows that has to be there. */
#define PG_PARA(text, rows, ink)                                              \
    do {                                                                      \
        if (!pg_para((text), (rows), (ink))) {                                \
            T_FAIL("%s: \"%s\" missing", pg_what, (text));                   \
        }                                                                     \
    } while (0)

/** @brief The page drawn as it is posed. */
static inline void pg_draw(void)
{
    memset(g_fb, 0, (size_t)UI_PANEL_W * UI_PANEL_H * sizeof(*g_fb));
    plane_screen_invalidate();
    plane_screen()->render(&g_cv, 0);
}

/** @brief The finger down and up on a control, no frame between: the pose
 *         stays.  @param id the control  @param arg its argument */
static inline void pg_tap(plane_ctl_id_t id, int arg)
{
    const gfx_rect_t r = plane_screen_part(id, arg);
    if (gfx_rect_empty(r)) {
        T_FAIL("%s: no control %d %d", pg_what, (int)id, arg);
        return;
    }
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
}

/** @brief How the plane's node stands. */
static inline void pg_node(bool fresh_view, bool old, bool accepted)
{
    srv_view_t v;
    memset(&v, 0, sizeof(v));
    v.fresh = v.win_fresh = v.pw_fresh = fresh_view;
    v.win_st = (uint8_t)(old ? SRV_WINS_NONE : SRV_WINS_ON);
    v.bond = (uint8_t)SRVB_BONDED;
    v.f.panel = RCNODE_SRV_LINKED;
    v.f.flags = (uint16_t)(RCNODE_SF_IOMCU
                           | (accepted ? RCNODE_SF_ACCEPTED : 0u));
    srvn_screen_set_view(&v, 1000u);
}

/** @brief The glider, a servo at every position, on the bench or on its
 *         node; the card in.  @param node on the node */
static inline void pg_place(bool node)
{
    static plane_t p;
    pcard_fresh();
    on_plane();
    plane_ctl_new(PLANE_GLIDER);
    p = fresh(PLANE_GLIDER);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_AIRBRAKES, 1u), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_CROSS), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_OTHERS, 2u), PLANE_OK);
    if (node) {
        CHECK_EQ(plane_set_node(&p, ADDR, "rcbench-srv-3A10"), PLANE_OK);
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(&p, keys);
    for (size_t i = 0u; i < n; ++i) {
        CHECK_EQ(plane_set_servo(&p, keys[i], id_of(100u + (unsigned)i),
                                 NULL), PLANE_OK);
    }
    for (int i = 0; i < (int)PLANE_GROUPS; ++i) {
        (void)plane_set_goals(&p, (plane_group_t)i, &k_goals);
    }
    *plane_ctl_edit() = p;
    bind_node();
    pg_node(true, false, true);
    servo_run_node_store(NULL, NULL, NULL, 0u);
}

/** @brief One state of a step, the rows of READY as the page makes them. */
static inline void pg_pose(plane_step_t step, plane_run_t run,
                           plane_key_t key)
{
    plane_t *p = plane_ctl_edit();
    plane_batch_data_t *d = plane_ctl_batch();
    memset(&pb, 0, sizeof(pb));
    pl_go(PLANE_PAGE_BATCH);            /* the batch before is closed by it */
    pl_v.pop = (uint8_t)PLANE_POP_NONE;
    memset(&pb, 0, sizeof(pb));
    memset(d, 0, sizeof(*d));
    p->run = (uint8_t)run;
    p->batch = 7u;
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        p->pos[k].state = (uint8_t)PLANE_OPEN;
        memset(&p->pos[k].learned, 0, sizeof(p->pos[k].learned));
        memcpy(d->row[k].servo, p->pos[k].servo, sizeof(d->row[k].servo));
    }
    d->number = 7u;
    d->run = pb.run = (uint8_t)run;
    d->writes = pb.writes = run == PLANE_RUN_RUDDER_AUTO;
    pb.on = true;
    pb.b.p = p;
    pb.b.step = (uint8_t)step;
    pb.b.key = key;
    pb.b.ports = (uint8_t)pl_ports();
    for (unsigned i = 0u; i < PLANE_NODE_PORTS; ++i) {
        pb.b.at[i] = i == 0u ? key : PLANE_K_NONE;
    }
    (void)snprintf(pg_what, sizeof(pg_what), "lang %d, step %d, run %d, at %d",
                   (int)ui_text_language(), (int)step, (int)run, (int)key);
    pb_rows_tick();
}

/** @brief Both languages for a page. */
#define EACH_LANGUAGE                                                         \
    for (int lang = 0; lang < (int)UI_LANG_COUNT                              \
                       && (ui_text_set_language((ui_lang_t)lang), true);      \
         ++lang)

/** @brief The name of a position.  @param key it  @return its name */
static inline const char *name_of(plane_key_t key)
{
    static char name[48];
    return pl_pos_name(plane_ctl_plane(), key, name, sizeof(name));
}

/** @brief A text with its numbers in it.  @param fmt the text
 *  @param a the first  @param b the second  @return it */
static inline const char *with(const char *fmt, unsigned a, unsigned b)
{
    static char t[128];
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
    (void)snprintf(t, sizeof(t), fmt, a, b);
#pragma GCC diagnostic pop
    return t;
}
