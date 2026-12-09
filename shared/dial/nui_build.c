/**
 * @file nui_build.c
 * @brief Placing the bench's parts on a board's frame (nui.h): the band,
 *        the strip, a row of buttons, a list with its scroll bar, a row
 *        of keys, the state line; and the finger's gesture.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nui.h"

#include <string.h>

#include "ui_theme.h"

/** @brief A list's scroll bar's width and its gap to the rows, px. @{ */
#define SCROLL_W   4
#define SCROLL_GAP 6 /**< the gap */
/** @} */
/** @brief The tag's text padding and its chevron's room, px. @{ */
#define TAG_PAD  8
#define TAG_CHEV 14 /**< the chevron */
/** @} */
/** @brief The state line's height and the gap between its parts, px. @{ */
#define STATE_H   16
#define STATE_GAP 10 /**< between parts */
/** @} */

/**
 * @brief The span over rows y to y + h - 1, @p in px and the page's inset
 *        inside it.
 * @param p  the page
 * @param y  the top
 * @param h  the height
 * @param in px kept off the outline
 * @param x0 receives the first column
 * @param x1 receives one past the last
 */
static void span_in(const nui_page_t *p, int y, int h, int in, int *x0,
                    int *x1)
{
    const nui_frame_t *f = nui_frame(p->geo);
    in += p->inset;
    if (!nui_span(f, y, y + h, x0, x1)) {
        *x0 = *x1 = f->w / 2;
        return;
    }
    *x0 += in;
    *x1 -= in;
    if (*x1 < *x0) {
        *x0 = *x1 = (*x0 + *x1) / 2;
    }
}

void nui_band(nui_page_t *p, const char *title, const char *back,
              uint16_t act, const nui_state_t *st)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const char *t = title != NULL ? title : "";
    if (f->back_strip) {
        int x0 = 0;
        int x1 = 0;
        span_in(p, f->tag_y, f->tag_h, 2, &x0, &x1);
        if (st != NULL && f->state_y == f->tag_y) {
            /* The state line shares the row: the title left of it. */
            const unsigned first = p->n;
            nui_state(p, f->state_y, st);
            for (unsigned i = first; i < p->n; ++i) {
                x1 = p->it[i].r.x - 8 < x1 ? p->it[i].r.x - 8 : x1;
            }
            st = NULL;
        }
        /* A title wider than the band at 6x12 drops its first words:
         * "INA228-MESSBEREICH" reads "MESSBEREICH". */
        const gfx_font_t *small = nui_font(NUI_FONT_6);
        while (gfx_text_width(small, t, 1) > x1 - x0 - 8) {
            const char *sp = strpbrk(t, " -");
            if (sp == NULL || sp[1] == '\0') {
                break;
            }
            t = sp + 1;
        }
        nui_item_t *it = nui_add(p, NUI_K_TAG,
                                 gfx_rect_make(x0, f->tag_y, x1 - x0,
                                               f->tag_h), 0u);
        nui_copy(it->text, sizeof it->text, t);
        it->font = nui_fit(t, x1 - x0 - 8, f->tag_h, NUI_FONT_16);
        p->back = back != NULL ? act : 0u;
        nui_copy(p->back_word, sizeof p->back_word,
                 back != NULL ? back : "");
    } else {
        const bool bk = back != NULL;
        const int room = f->tag_w - 2 * TAG_PAD - (bk ? TAG_CHEV : 0);
        const uint8_t font = nui_fit(t, room, f->tap - 8, NUI_FONT_16);
        int w = gfx_text_width(nui_font(font), t, 1) + 2 * TAG_PAD
                + (bk ? TAG_CHEV : 0);
        w = w < f->tap ? f->tap : w > f->tag_w ? f->tag_w : w;
        nui_item_t *it = nui_add(p, NUI_K_TAG,
                                 gfx_rect_make((f->w - w) / 2, f->tag_y, w,
                                               f->tap), bk ? act : 0u);
        nui_copy(it->text, sizeof it->text, t);
        it->font = NUI_FONT_16;
        it->flags = bk ? NUI_F_BACK : 0u;
    }
    if (st != NULL) {
        nui_state(p, f->state_y, st);
    }
}

/**
 * @brief Buttons side by side in one row.
 * @param p  the page
 * @param y  the row's top
 * @param b  the buttons
 * @param n  their count
 * @param x0 the row's first column
 * @param x1 one past its last
 */
static void button_row(nui_page_t *p, int y, const nui_btn_t *b, unsigned n,
                       int x0, int x1)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const int w = (x1 - x0 - (int)(n - 1u) * f->gap) / (int)n;
    for (unsigned i = 0u; i < n; ++i) {
        const int x = x0 + (int)i * (w + f->gap);
        nui_item_t *it = nui_add(p, NUI_K_BTN, gfx_rect_make(x, y, w, f->tap),
                                 b[i].act);
        nui_copy(it->text, sizeof it->text, b[i].label);
        it->fill = b[i].fill != 0u ? b[i].fill : (uint8_t)UI_C_PANEL_HI;
        it->flags = b[i].flags;
        it->font = f->font;
    }
}

void nui_buttons(nui_page_t *p, int y, const nui_btn_t *b, unsigned n)
{
    const nui_frame_t *f = nui_frame(p->geo);
    if (b == NULL || n == 0u) {
        return;
    }
    unsigned done = 0u;
    while (done < n) {
        int x0 = 0;
        int x1 = 0;
        span_in(p, y, f->tap, 1, &x0, &x1);
        int k = (x1 - x0 + f->gap) / (f->tap + f->gap);
        k = k < 1 ? 1 : k;
        unsigned m = n - done;
        m = m > (unsigned)k ? (unsigned)k : m;
        button_row(p, y, &b[done], m, x0, x1);
        done += m;
        y -= f->pitch;
    }
}

void nui_strip(nui_page_t *p, const nui_btn_t *b, unsigned n)
{
    nui_btn_t all[4];
    unsigned k = 0u;
    if (p->back != 0u) {
        all[k++] = (nui_btn_t){ p->back_word, p->back, 0u, 0u };
    }
    for (unsigned i = 0u; b != NULL && i < n && i < 3u; ++i) {
        all[k++] = b[i];
    }
    nui_buttons(p, nui_frame(p->geo)->strip_y, all, k);
}

unsigned nui_rows_fit(const nui_frame_t *f, int y0, int y1)
{
    const int k = (y1 - y0 + f->gap) / f->pitch;
    return k > 0 ? (unsigned)k : 0u;
}

unsigned nui_list(nui_page_t *p, int y0, int y1, const nui_row_t *rows,
                  unsigned n, unsigned top, uint16_t act0, uint8_t kind)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const unsigned fit = nui_rows_fit(f, y0, y1);
    if (rows == NULL || n == 0u || fit == 0u) {
        return 0u;
    }
    const bool scroll = n > fit;
    const unsigned shown = scroll ? fit : n;
    if (top + shown > n) {
        top = n - shown;
    }
    /* Every row takes the narrowest span, as the panel's rows share one
     * width, and a scroll bar runs straight beside them. */
    int rx0 = 0;
    int rx1 = 0;
    const int last = y0 + (int)(shown - 1u) * f->pitch;
    span_in(p, y0, last + f->tap - y0, 1, &rx0, &rx1);
    if (scroll) {
        rx1 -= SCROLL_W + SCROLL_GAP;
        p->pitch = f->pitch;
    }
    for (unsigned j = 0u; j < shown; ++j) {
        const unsigned i = top + j;
        const int y = y0 + (int)j * f->pitch;
        nui_item_t *it = nui_add(p, kind, gfx_rect_make(rx0, y, rx1 - rx0,
                                                       f->tap),
                                 act0 != 0u ? (uint16_t)(act0 + i) : 0u);
        nui_copy(it->text, sizeof it->text, rows[i].label);
        nui_copy(it->val, sizeof it->val, rows[i].value);
        if (rows[i].ink != 0u) {
            it->ink = rows[i].ink;
        }
        it->flags = rows[i].flags;
        it->font = f->font;
    }
    if (scroll) {
        nui_item_t *sb = nui_add(p, NUI_K_SCROLL,
                                 gfx_rect_make(rx1 + SCROLL_GAP, y0,
                                               SCROLL_W,
                                               last + f->tap - y0), 0u);
        sb->v = (int16_t)top;
        sb->v2 = (int16_t)shown;
        sb->v3 = (int16_t)n;
    }
    return shown;
}

void nui_keys(nui_page_t *p, int y, int h, const nui_btn_t *keys,
              unsigned n)
{
    if (keys == NULL || n == 0u) {
        return;
    }
    int x0 = 0;
    int x1 = 0;
    span_in(p, y, h, 0, &x0, &x1);
    const int gap = 4;
    const int w = (x1 - x0 - (int)(n - 1u) * gap) / (int)n;
    /* The keys' rest centers them. */
    x0 += (x1 - x0 - ((int)n * w + (int)(n - 1u) * gap)) / 2;
    for (unsigned i = 0u; i < n; ++i) {
        if (keys[i].label == NULL || keys[i].label[0] == '\0') {
            continue;
        }
        nui_item_t *it = nui_add(p, NUI_K_KEY,
                                 gfx_rect_make(x0 + (int)i * (w + gap), y, w,
                                               h), keys[i].act);
        nui_copy(it->text, sizeof it->text, keys[i].label);
        it->fill = keys[i].fill != 0u ? keys[i].fill
                                      : (uint8_t)UI_C_PANEL_SUNK;
        it->flags = keys[i].flags | NUI_F_NOWRAP;
        it->font = NUI_FONT_16;
    }
}

void nui_state(nui_page_t *p, int y, const nui_state_t *st)
{
    const nui_frame_t *f = nui_frame(p->geo);
    if (st == NULL) {
        return;
    }
    const char *word = st->word != NULL ? st->word : "";
    const int ww = 13 + gfx_text_width(nui_font(NUI_FONT_8), word, 1);
    const int bw = st->bars >= 0 ? 18 : 0;
    const int tw = st->batt_pct >= 0 ? 22 + 5 + 4 * 6 : 3 * 8;
    const int total = ww + (bw > 0 ? STATE_GAP + bw : 0) + STATE_GAP + tw;
    int x = (f->w - total) / 2;
    if (f->state_y == f->tag_y) {
        /* On the band's row (landscape): at the row's right end. */
        int x0 = 0;
        int x1 = 0;
        span_in(p, y, STATE_H, 4, &x0, &x1);
        x = x1 - total;
    }
    nui_item_t *it = nui_add(p, NUI_K_STATE, gfx_rect_make(x, y, ww, STATE_H),
                             0u);
    nui_copy(it->text, sizeof it->text, word);
    it->ink = st->linked ? UI_C_OK : UI_C_TEXT_FAINT;
    x += ww + STATE_GAP;
    if (bw > 0) {
        it = nui_add(p, NUI_K_BARS, gfx_rect_make(x, y, bw, STATE_H), 0u);
        it->v = (int16_t)(int)st->bars;
        it->ink = UI_C_OK;
        x += bw + STATE_GAP;
    }
    it = nui_add(p, NUI_K_BATT, gfx_rect_make(x, y, tw, STATE_H), 0u);
    if (st->batt_pct < 0) {
        nui_copy(it->text, sizeof it->text, "USB");
        it->ink = UI_C_TEXT_DIM;
    } else {
        it->v = st->batt_pct;
        it->ink = st->batt_low ? UI_C_WARN : UI_C_OK;
    }
}

/* ---------------------------------------------------------------- touch */

void nui_touch_init(nui_touch_t *t)
{
    if (t != NULL) {
        memset(t, 0, sizeof *t);
    }
}

/**
 * @brief Whether the finger is still on its target.
 * @param t the gesture
 * @param p the page
 * @return true when the target's rectangle holds the last point
 */
static bool on_target(const nui_touch_t *t, const nui_page_t *p)
{
    const nui_item_t *it = nui_find(p, t->act);
    return it != NULL && gfx_rect_contains(it->r, t->x, t->y);
}

void nui_touch_step(nui_touch_t *t, const nui_page_t *p, bool down, int x,
                    int y, uint32_t now, nui_ev_t *ev)
{
    if (ev == NULL) {
        return;
    }
    memset(ev, 0, sizeof *ev);
    if (t == NULL || p == NULL) {
        return;
    }
    const nui_frame_t *f = nui_frame(p->geo);
    if (down && !t->down) {
        t->down = true;
        t->drag = false;
        t->x0 = t->x = (int16_t)x;
        t->y0 = t->y = t->y_row = (int16_t)y;
        t->act = nui_hit(p, x, y, &t->off);
        const nui_item_t *it = nui_find(p, t->act);
        t->flags = it != NULL ? it->flags : 0u;
        if (t->act != 0u && !t->off && (t->flags & NUI_F_REPEAT) != 0u) {
            ev->tap = t->act;
            t->t_rep = now + NUI_REPEAT_MS;
        }
        return;
    }
    if (down) {
        t->x = (int16_t)x;
        t->y = (int16_t)y;
        const int dx = x - t->x0;
        const int dy = y - t->y0;
        if (!t->drag && (dx * dx + dy * dy > f->drag * f->drag)) {
            t->drag = (t->flags & NUI_F_REPEAT) == 0u || !on_target(t, p);
            t->y_row = t->y0;
        }
        if (t->drag && p->pitch > 0) {
            while (t->y_row - y >= p->pitch && ev->rows < 100) {
                ++ev->rows;
                t->y_row = (int16_t)(t->y_row - p->pitch);
            }
            while (y - t->y_row >= p->pitch && ev->rows > -100) {
                --ev->rows;
                t->y_row = (int16_t)(t->y_row + p->pitch);
            }
        }
        if (!t->drag && t->act != 0u && !t->off
            && (t->flags & NUI_F_REPEAT) != 0u && on_target(t, p)
            && (int32_t)(now - t->t_rep) >= 0) {
            ev->tap = t->act;
            t->t_rep += NUI_REPEAT_EVERY_MS;
            if ((int32_t)(now - t->t_rep) >= 0) {
                t->t_rep = now + NUI_REPEAT_EVERY_MS;  /* a late read */
            }
        }
        return;
    }
    if (t->down) {
        t->down = false;
        if (!t->drag && t->act != 0u && (t->flags & NUI_F_REPEAT) == 0u
            && on_target(t, p)) {
            ev->tap = t->act;
            ev->tap_off = t->off;
        }
        t->act = 0u;
    }
}

uint16_t nui_touch_pressed(const nui_touch_t *t, const nui_page_t *p)
{
    if (t == NULL || p == NULL || !t->down || t->drag || t->off
        || t->act == 0u || !on_target(t, p)) {
        return 0u;
    }
    return t->act;
}
