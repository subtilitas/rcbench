/**
 * @file
 * @brief The screen guide's pages, geometry and drawing (ui_help.h).
 *
 * The dock is 480 x 488px, 8px in from the panel's left or right edge,
 * from y 64 to 552: 4px under the band and 4px above the alert band, so an
 * alert covers none of it.  Inside, in panel coordinates from the dock's
 * top: a 36px header with the page's title and "n / m", the items from
 * 44px, the web line and CLOSE at the bottom.  PREV and NEXT sit in the
 * band, in the home tag's place, the same on every page and every screen.
 * An item is its number in a 28px badge, then its label in the accent
 * colour, two spaces and its text in the 10 x 20 face, broken at spaces
 * into rows of 41 cells, 21px apart, 8px between two items.  Five items of
 * 3 rows take 347px of the 351px between the header and the web line.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ui_help.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "ui_theme.h"
#include "ui_widgets.h"

/** @brief The panel's width, UI_PANEL_W px. */
#define PANEL_W UI_PANEL_W
/** @brief The dock's width: 480px. */
#define DOCK_W     480
/** @brief The dock's height: 488px, y 64 to 552. */
#define DOCK_H     488
/** @brief The dock's distance to the panel's edge, the band and the
 *         live half: 8px. */
#define DOCK_M     8
/** @brief The dock's top: 4px under the band. */
#define DOCK_Y     (UI_BAND_H + 4)
/** @brief The text's padding inside the dock: 16px. */
#define PAD        16
/** @brief The header's height: 36px. */
#define HEAD_H     36
/** @brief A row of text to the next: 21px. */
#define PITCH      21
/** @brief More between two items: 8px. */
#define ITEM_GAP   8
/** @brief A badge's side: 28px. */
#define BADGE      28
/** @brief A badge's distance to its control's corner: 4px. */
#define BADGE_IN   4
/** @brief The dark ring round a badge's accent disc: 2px. */
#define BADGE_RING 2
/** @brief The item text's start right of the badge: 36px from the pad. */
#define TEXT_DX    (BADGE + 8)
/** @brief The cells of an item's row: 41. */
#define CELLS      ((DOCK_W - 2 * PAD - TEXT_DX) / 10)
/** @brief The cells of the note's and the web line's rows: 44. */
#define CELLS_FULL ((DOCK_W - 2 * PAD) / 10)
/** @brief A button: 140 x 48px. */
#define BTN_W      140
/** @brief A button's height: 48px. */
#define BTN_H      UI_BTN_H
/** @brief Between two buttons: 10px. */
#define BTN_GAP    10
/** @brief CLOSE's top: 8px above the dock's bottom less its height,
 *         y 496. */
#define BTN_Y      (DOCK_Y + DOCK_H - DOCK_M - BTN_H)
/** @brief PREV's left edge in the band: the home tag's, x 8. */
#define NAV_X      UI_TAG_X
/** @brief PREV's and NEXT's top in the band: STOP's, y 6. */
#define NAV_Y      6
/** @brief PREV's and NEXT's width: 124px. */
#define NAV_W      124
/** @brief Between PREV and NEXT: 8px. */
#define NAV_GAP    8
/**
 * @brief Where NEXT ends: x 264.  The widest row of the band's chips starts
 *        at x 270 and is hit from x 268 (test_nav_bubble), so the two
 *        buttons never cover a chip, "?" or STOP.
 */
#define NAV_END    (NAV_X + 2 * NAV_W + NAV_GAP)
/** @brief The web line's top: a row and 8px above the buttons, y 467. */
#define WEB_Y      (BTN_Y - ITEM_GAP - PITCH)
/** @brief The brackets' distance outside their control: 3px, 2px wide. */
#define OUTLINE    3
/** @brief A bracket's leg: 16px, or half the side of a smaller control. */
#define CORNER     16

_Static_assert(DOCK_Y + DOCK_H + 4 == UI_ALERT_Y,
               "the dock ends 4px above the alert band");
_Static_assert(NAV_END <= 268, "PREV and NEXT end left of every chip");
_Static_assert(NAV_Y + BTN_H <= UI_BAND_H - 6,
               "PREV and NEXT end 6px above the band's bottom, as STOP");
_Static_assert(UI_HELP_ITEMS * UI_HELP_ROWS * PITCH
                   + (UI_HELP_ITEMS - 1) * ITEM_GAP
                   <= WEB_Y - ITEM_GAP - (DOCK_Y + HEAD_H + ITEM_GAP),
               "five items of three rows fit above the web line");

/** @brief The dock's text buffers.  Static: the guide is drawn by the
 *         render loop alone, and the render task's stack is budgeted. */
typedef struct {
    char text[400];  /**< an item's label and text as the dock shows them */
    char row[200];   /**< one row of text, or of another text the dock draws */
} dock_buf_t;

/** @brief The dock's buffers. */
static dock_buf_t s_dock;

int ui_help_count(const ui_screen_t *scr, bool armed)
{
    if (scr == NULL || scr->help_count == NULL || scr->help_page == NULL) {
        return 0;
    }
    const int all = scr->help_count();
    if (!armed) {
        return (all > 0) ? all : 0;
    }
    int n = 0;
    for (int i = 0; i < all; ++i) {
        ui_help_page_t p = { 0 };
        if (scr->help_page(i, &p) && p.armed_ok) {
            ++n;
        }
    }
    return n;
}

bool ui_help_page(const ui_screen_t *scr, bool armed, int n,
                  ui_help_page_t *out)
{
    if (scr == NULL || scr->help_count == NULL || scr->help_page == NULL
        || out == NULL || n < 0) {
        return false;
    }
    const int all = scr->help_count();
    for (int i = 0; i < all; ++i) {
        memset(out, 0, sizeof(*out));
        if (!scr->help_page(i, out) || (armed && !out->armed_ok)) {
            continue;
        }
        if (n-- == 0) {
            if (out->count > UI_HELP_ITEMS) {
                out->count = UI_HELP_ITEMS;
            }
            return true;
        }
    }
    return false;
}

bool ui_help_armed_note(const ui_screen_t *scr, bool armed)
{
    return armed && ui_help_count(scr, true) < ui_help_count(scr, false);
}

/**
 * @brief One step of the 32-bit FNV-1a hash.
 * @param h The hash so far.
 * @param p The bytes.
 * @param n Their count.
 * @return The hash with the bytes.
 */
static uint32_t fnv(uint32_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    for (size_t i = 0; i < n; ++i) {
        h = (h ^ b[i]) * 16777619u;
    }
    return h;
}

/**
 * @brief One step of the hash over the four bytes of @p v, low first.
 * @param h The hash so far.
 * @param v The value.
 * @return The hash with the value.
 */
static uint32_t fnv_int(uint32_t h, int v)
{
    const uint32_t u = (uint32_t)v;
    const uint8_t b[4] = { (uint8_t)u, (uint8_t)(u >> 8), (uint8_t)(u >> 16),
                           (uint8_t)(u >> 24) };
    return fnv(h, b, sizeof(b));
}

uint32_t ui_help_set_key(const ui_screen_t *scr, bool armed)
{
    const int count = ui_help_count(scr, armed);
    uint32_t h = fnv_int(2166136261u, count);
    for (int i = 0; i < count; ++i) {
        ui_help_page_t p = { 0 };
        if (ui_help_page(scr, armed, i, &p)) {
            h = fnv_int(h, (int)p.title);
        }
    }
    return h;
}

gfx_rect_t ui_help_dock_rect(ui_help_side_t side)
{
    const int x = (side == UI_HELP_DOCK_LEFT) ? DOCK_M
                                              : PANEL_W - DOCK_M - DOCK_W;
    return gfx_rect_make(x, DOCK_Y, DOCK_W, DOCK_H);
}

gfx_rect_t ui_help_live_rect(ui_help_side_t side)
{
    const int w = PANEL_W - DOCK_W - 2 * DOCK_M;
    return gfx_rect_make((side == UI_HELP_DOCK_LEFT) ? PANEL_W - w : 0,
                         UI_BAND_H, w, UI_BODY_H);
}

bool ui_help_add(ui_help_page_t *p, const char *label, ui_text_id_t text,
                 gfx_rect_t r)
{
    return ui_help_add_at(p, label, text, r, UI_HELP_AT_LEFT);
}

bool ui_help_add_at(ui_help_page_t *p, const char *label, ui_text_id_t text,
                    gfx_rect_t r, ui_help_at_t at)
{
    if (p == NULL || p->count >= UI_HELP_ITEMS) {
        return false;
    }
    if (r.y >= 0) {
        gfx_rect_t live = ui_help_live_rect(p->side);
        live.y = 0;
        if (!gfx_rect_intersect(r, live, &r)) {
            return false;
        }
    }
    if (r.w <= 0 || r.h <= 0) {
        return false;
    }
    p->item[p->count++] = (ui_help_item_t){ label, text, r, at };
    return true;
}

/**
 * @brief The half of the body the dock takes, in panel coordinates.
 * @param side The dock's side.
 * @return The rect beside ui_help_live_rect().
 */
static gfx_rect_t column_rect(ui_help_side_t side)
{
    const gfx_rect_t live = ui_help_live_rect(side);
    return gfx_rect_make((side == UI_HELP_DOCK_LEFT) ? 0 : live.w,
                         UI_BAND_H, PANEL_W - live.w, UI_BODY_H);
}

gfx_rect_t ui_help_button_rect(ui_help_side_t side, ui_help_hit_t hit)
{
    if (hit != UI_HELP_HIT_PREV && hit != UI_HELP_HIT_NEXT
        && hit != UI_HELP_HIT_CLOSE) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    if (hit == UI_HELP_HIT_CLOSE) {
        const gfx_rect_t d = ui_help_dock_rect(side);
        return gfx_rect_make(d.x + (DOCK_W - BTN_W) / 2, BTN_Y, BTN_W, BTN_H);
    }
    /* PREV and NEXT in the band, whatever the side: a second tap at the
     * same spot turns the next page, never a control under it. */
    const int k = (int)hit - (int)UI_HELP_HIT_PREV;
    return gfx_rect_make(NAV_X + k * (NAV_W + NAV_GAP), NAV_Y, NAV_W, BTN_H);
}

/** @brief A badge's place (ui_help_badge_rect()). */
typedef enum {
    SPOT_IN_TL = 0,  /**< inside the top-left corner                    */
    SPOT_IN_TR,      /**< inside the top-right corner                   */
    SPOT_OUT_L,      /**< left of the control, centered                 */
    SPOT_OUT_R,      /**< right of the control, centered                */
    SPOT_IN_BL,      /**< inside the bottom-left corner                 */
    SPOT_IN_BR,      /**< inside the bottom-right corner                */
    SPOT_IN_C,       /**< in the control's middle                       */
    SPOT_ON_L,       /**< centered on the left edge                     */
    SPOT_OUT_T,      /**< above the control's left end                  */
    SPOT_OUT_B,      /**< under the control's left end                  */
    SPOT_ON_TL,      /**< centered on the top-left corner               */
} spot_t;

_Static_assert(SPOT_ON_TL + 1 == UI_HELP_SPOTS, "one spot a place");

/** @brief The places of a control 56px or more each way, in order. */
static const uint8_t k_order_big[UI_HELP_SPOTS] = {
    SPOT_IN_TL, SPOT_IN_TR, SPOT_OUT_L, SPOT_OUT_R, SPOT_IN_BL, SPOT_IN_BR,
    SPOT_IN_C, SPOT_ON_L, SPOT_OUT_T, SPOT_OUT_B, SPOT_ON_TL,
};
/** @brief The places of a smaller control, in order. */
static const uint8_t k_order_small[UI_HELP_SPOTS] = {
    SPOT_OUT_L, SPOT_IN_TL, SPOT_IN_TR, SPOT_OUT_R, SPOT_ON_L, SPOT_IN_C,
    SPOT_OUT_T, SPOT_OUT_B, SPOT_IN_BL, SPOT_IN_BR, SPOT_ON_TL,
};
/** @brief The places of an item marked UI_HELP_AT_RIGHT, in order. */
static const uint8_t k_order_right[UI_HELP_SPOTS] = {
    SPOT_IN_TR, SPOT_OUT_R, SPOT_IN_BR, SPOT_OUT_L, SPOT_IN_TL, SPOT_IN_BL,
    SPOT_IN_C, SPOT_ON_L, SPOT_OUT_T, SPOT_OUT_B, SPOT_ON_TL,
};

/** @brief The places of a control in the band, under the band: below its
 *         left end, its right end, its middle, left and right of it.  The
 *         rest repeat the first. */
#define BAND_SPOTS 5

/**
 * @brief Place @p k of item @p i's badge, in panel coordinates.
 * @param p The page.
 * @param i The item.
 * @param k The place, 0 to UI_HELP_SPOTS - 1, in the item's order.
 * @return The badge's rect there.
 */
static gfx_rect_t spot_rect(const ui_help_page_t *p, int i, int k)
{
    const gfx_rect_t r = p->item[i].rect;
    if (r.y < 0) {
        /* In the band: under it. */
        static const int8_t k_band[BAND_SPOTS] = { 0, 1, 2, 3, 4 };
        const int b = (k < BAND_SPOTS) ? k_band[k] : 0;
        const int x = (b == 1) ? r.x + r.w - BADGE
                      : (b == 2) ? r.x + (r.w - BADGE) / 2
                      : (b == 3) ? r.x - BADGE_IN - BADGE
                      : (b == 4) ? r.x + r.w + BADGE_IN
                                 : r.x;
        return gfx_rect_make(x, UI_BAND_H + BADGE_IN, BADGE, BADGE);
    }
    const uint8_t *order = (p->item[i].at == UI_HELP_AT_RIGHT) ? k_order_right
                           : (r.h < 2 * BADGE || r.w < 2 * BADGE)
                               ? k_order_small
                               : k_order_big;
    const int y = UI_BAND_H + r.y;
    const int left = r.x + BADGE_IN;
    const int right = r.x + r.w - BADGE_IN - BADGE;
    const int top = y + BADGE_IN;
    const int bottom = y + r.h - BADGE_IN - BADGE;
    const int mid = y + (r.h - BADGE) / 2;
    switch ((spot_t)order[k]) {
    case SPOT_IN_TR: return gfx_rect_make(right, top, BADGE, BADGE);
    case SPOT_OUT_L:
        return gfx_rect_make(r.x - BADGE_IN - BADGE, mid, BADGE, BADGE);
    case SPOT_OUT_R:
        return gfx_rect_make(r.x + r.w + BADGE_IN, mid, BADGE, BADGE);
    case SPOT_IN_BL: return gfx_rect_make(left, bottom, BADGE, BADGE);
    case SPOT_IN_BR: return gfx_rect_make(right, bottom, BADGE, BADGE);
    case SPOT_OUT_T:
        return gfx_rect_make(left, y - BADGE_IN - BADGE, BADGE, BADGE);
    case SPOT_OUT_B:
        return gfx_rect_make(left, y + r.h + BADGE_IN, BADGE, BADGE);
    case SPOT_IN_C:
        return gfx_rect_make(r.x + (r.w - BADGE) / 2, mid, BADGE, BADGE);
    case SPOT_ON_L:
        return gfx_rect_make(r.x - BADGE / 2, mid, BADGE, BADGE);
    case SPOT_ON_TL:
        return gfx_rect_make(r.x - BADGE / 2, y - BADGE / 2, BADGE, BADGE);
    case SPOT_IN_TL:
    default:
        return gfx_rect_make(left, top, BADGE, BADGE);
    }
}

/** @brief What the guide noted of the strings a screen drew under a page:
 *         for each item, the places a string covers. */
typedef struct {
    ui_help_page_t page;   /**< the page noted, its items' rects and side */
    uint32_t key;          /**< marks_rects_key() of the page             */
    bool     valid;        /**< a page is noted                           */
    bool     on;           /**< strings are noted now                     */
    const gfx_color_t *root; /**< the panel canvas's first pixel          */
    int32_t  stride;       /**< its row, in pixels                        */
    /** @brief Bit k set: place k of the item covers a string. */
    uint16_t covered[UI_HELP_ITEMS];
} watch_t;

/** @brief The strings noted; one guide shows at a time. */
static watch_t s_watch;

_Static_assert(UI_HELP_SPOTS <= 16, "the places fit the covered bits");

/** @brief A string's cell carries empty rows above and below its ink: 2px
 *         at each edge are not counted as covered. */
#define INK_SLACK 2

/**
 * @brief Whether rects @p a and @p b come closer than @p gap px.
 * @param a   A rect.
 * @param b   Another.
 * @param gap The distance; 0 for an overlap.
 * @return True when they do.
 */
static bool rects_near(gfx_rect_t a, gfx_rect_t b, int gap)
{
    return a.x < b.x + b.w + gap && b.x < a.x + a.w + gap
           && a.y < b.y + b.h + gap && b.y < a.y + a.h + gap;
}

/**
 * @brief Whether @p b lies wholly in the live half of @p p's side.
 * @param p The page.
 * @param b The rect.
 * @return True when @p b lies wholly in the live half of @p p's side.
 */
static bool in_live(const ui_help_page_t *p, gfx_rect_t b)
{
    const gfx_rect_t live = ui_help_live_rect(p->side);
    return b.x >= live.x && b.y >= live.y && b.x + b.w <= live.x + live.w
           && b.y + b.h <= live.y + live.h;
}

/**
 * @brief Whether place @p k of item @p i's badge keeps the rules that need
 *        no strings: in the live half, 2px or more from the badges of the
 *        items before it in @p chosen, and over no other item's control
 *        unless it lies wholly on its own.  A place on its control's edge
 *        or corner is held to the other controls as one outside it is.
 * @param p      The page.
 * @param i      The item.
 * @param b      The place's rect.
 * @param chosen The badges of items 0 to @p i - 1.
 * @return True when place @p k of item @p i's badge keeps the rules that need
 *         no strings.
 */
static bool spot_fits(const ui_help_page_t *p, int i, gfx_rect_t b,
                      const gfx_rect_t *chosen)
{
    if (!in_live(p, b)) {
        return false;
    }
    for (int k = 0; k < i; ++k) {
        if (rects_near(b, chosen[k], 2)) {
            return false;
        }
    }
    gfx_rect_t own = p->item[i].rect;
    own.y = (int16_t)(own.y + UI_BAND_H);
    if (p->item[i].rect.y >= 0 && b.x >= own.x && b.y >= own.y
        && b.x + b.w <= own.x + own.w && b.y + b.h <= own.y + own.h) {
        return true;
    }
    for (int k = 0; k < p->count && k < UI_HELP_ITEMS; ++k) {
        gfx_rect_t o = p->item[k].rect;
        o.y = (int16_t)(o.y + UI_BAND_H);
        if (k != i && p->item[k].rect.y >= 0 && rects_near(b, o, 0)) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Item @p i's badge inside its control's top-left corner, or under
 *        the band below the left end of a control in the band.
 * @param p The page.
 * @param i The item.
 * @return The badge's rect.
 */
static gfx_rect_t top_left(const ui_help_page_t *p, int i)
{
    const gfx_rect_t r = p->item[i].rect;
    return gfx_rect_make(r.x + ((r.y < 0) ? 0 : BADGE_IN),
                         UI_BAND_H + ((r.y < 0) ? 0 : r.y) + BADGE_IN, BADGE,
                         BADGE);
}

/**
 * @brief A number for @p p's side and items' rects and corners: what the
 *        places of its badges are made from.
 * @param p The page.
 * @return A 32-bit FNV-1a hash.
 */
static uint32_t marks_rects_key(const ui_help_page_t *p);

/**
 * @brief The places of item @p i's badge that strings cover, as noted for
 *        @p p.
 * @param p The page.
 * @param i The item.
 * @return Bit k for place k; 0 when another page is noted.
 */
static uint16_t covered_bits(const ui_help_page_t *p, int i)
{
    if (!s_watch.valid || s_watch.key != marks_rects_key(p)) {
        return 0u;
    }
    return s_watch.covered[i];
}

gfx_rect_t ui_help_badge_rect(const ui_help_page_t *p, int i)
{
    gfx_rect_t chosen[UI_HELP_ITEMS] = { { 0, 0, 0, 0 } };
    const int n = (i < 0) ? 0 : (i < UI_HELP_ITEMS) ? i : UI_HELP_ITEMS - 1;
    for (int j = 0; j <= n; ++j) {
        const uint16_t covered = covered_bits(p, j);
        int pick = -1;
        int fit = -1;
        for (int k = 0; k < UI_HELP_SPOTS && pick < 0; ++k) {
            if (!spot_fits(p, j, spot_rect(p, j, k), chosen)) {
                continue;
            }
            if (fit < 0) {
                fit = k;
            }
            if ((covered & (1u << k)) == 0u) {
                pick = k;
            }
        }
        /* With none left by the other rules: the first place in the live
         * half, else inside the control's top-left corner. */
        for (int k = 0; k < UI_HELP_SPOTS && pick < 0 && fit < 0; ++k) {
            fit = in_live(p, spot_rect(p, j, k)) ? k : -1;
        }
        chosen[j] = (pick >= 0) ? spot_rect(p, j, pick)
                    : (fit >= 0) ? spot_rect(p, j, fit)
                                 : top_left(p, j);
    }
    return chosen[n];
}

/**
 * @brief The watch's function (gfx_text_watch()): marks the places of each
 *        item's badge that the string at @p ink covers.
 * @param c   The canvas the string was drawn on.
 * @param ink Where it shows, in @p c's coordinates.
 */
static void note_text(const gfx_canvas_t *c, gfx_rect_t ink)
{
    if (!s_watch.on || ink.h <= 2 * INK_SLACK) {
        return;
    }
    /* A sub-canvas shares the panel's pixels: its offset is where its
     * first pixel sits among them. */
    const ptrdiff_t off = c->pixels - s_watch.root;
    const int x = ink.x + (int)(off % s_watch.stride);
    const int y = ink.y + (int)(off / s_watch.stride) + INK_SLACK;
    const gfx_rect_t t = gfx_rect_make(x, y, ink.w, ink.h - 2 * INK_SLACK);
    const ui_help_page_t *p = &s_watch.page;
    for (int i = 0; i < p->count && i < UI_HELP_ITEMS; ++i) {
        for (int k = 0; k < UI_HELP_SPOTS; ++k) {
            if (rects_near(spot_rect(p, i, k), t, 0)) {
                s_watch.covered[i] |= (uint16_t)(1u << k);
            }
        }
    }
}

bool ui_help_watch_begin(const gfx_canvas_t *root, const ui_help_page_t *p)
{
    if (root == NULL || p == NULL) {
        return false;
    }
    const uint32_t key = marks_rects_key(p);
    const bool fresh = !s_watch.valid || s_watch.key != key;
    if (fresh) {
        memset(&s_watch, 0, sizeof(s_watch));
        s_watch.page  = *p;
        s_watch.key   = key;
        s_watch.valid = true;
    }
    s_watch.root   = root->pixels;
    s_watch.stride = (root->stride > 0) ? root->stride : 1;
    s_watch.on     = true;
    gfx_text_watch(note_text);
    return fresh;
}

void ui_help_watch_reset(void) { s_watch.valid = false; }

void ui_help_watch_end(void)
{
    s_watch.on = false;
    gfx_text_watch(NULL);
}

ui_help_hit_t ui_help_hit(const ui_help_page_t *p, int x, int y)
{
    if (p == NULL) {
        return UI_HELP_HIT_NONE;
    }
    for (int h = UI_HELP_HIT_PREV; h <= UI_HELP_HIT_CLOSE; ++h) {
        if (gfx_rect_contains(ui_help_button_rect(p->side, (ui_help_hit_t)h),
                              x, y)) {
            return (ui_help_hit_t)h;
        }
    }
    if (gfx_rect_contains(ui_help_dock_rect(p->side), x, y)) {
        return UI_HELP_HIT_DOCK;
    }
    for (int i = 0; i < p->count && i < UI_HELP_ITEMS; ++i) {
        if (gfx_rect_contains(ui_help_badge_rect(p, i), x, y)) {
            return UI_HELP_HIT_DOCK;
        }
    }
    return UI_HELP_HIT_NONE;
}

/* ------------------------------------------------------------- the text */

/** @brief The names of more than one word a row never splits: screen,
 *         tile and part names the guide quotes. */
static const char *const k_held[] = {
    "SD CARD", "PD MINI", "MOTOR & ESC", "ESC STICK", "LIMIT RUN",
    "RUDDER AUTO", "RUDER AUTO", "PANEL UPDATE",
};

/**
 * @brief Whether the space at @p s[@p i] lies inside one of k_held, as a
 *        whole word sequence of @p s.
 * @param s The text left.
 * @param i The space's byte.
 * @return True when a row must not end there.
 */
static bool held_at(const char *s, size_t i)
{
    for (size_t k = 0u; k < sizeof(k_held) / sizeof(k_held[0]); ++k) {
        const char *name = k_held[k];
        const size_t n = strlen(name);
        for (size_t j = 0u; j < n; ++j) {
            if (name[j] != ' ' || j > i) {
                continue;
            }
            const size_t start = i - j;
            if (strncmp(s + start, name, n) == 0
                && (start == 0u || s[start - 1u] < 'A' || s[start - 1u] > 'Z')
                && (s[start + n] < 'A' || s[start + n] > 'Z')) {
                return true;
            }
        }
    }
    return false;
}

size_t ui_help_row_len(const char *s, int cells)
{
    if (gfx_text_cells(s) <= cells) {
        return strlen(s);
    }
    const size_t max = gfx_text_prefix(s, cells);
    for (size_t i = max; i > 0u; --i) {
        if (s[i] == ' ' && !held_at(s, i)) {
            return i;
        }
    }
    for (size_t i = max; i > 0u; --i) {
        if (s[i] == ' ') {
            return i;
        }
    }
    return max;
}

/**
 * @brief The cells the first @p len bytes of @p s take: its code points,
 *        so a two-byte umlaut takes one cell as it does when drawn.
 * @param s   The text.
 * @param len Its bytes to count.
 * @return The cells.
 */
static int cells_n(const char *s, size_t len)
{
    const char *at = s;
    int n = 0;
    while ((size_t)(at - s) < len && gfx_utf8_next(&at) != 0u) {
        ++n;
    }
    return n;
}

/**
 * @brief Draw @p len bytes of @p s at (@p x, @p y) in @p col.
 * @param c   The canvas.
 * @param x   The left edge.
 * @param y   The top.
 * @param s   The text.
 * @param len Its bytes to draw.
 * @param col The colour.
 */
static void text_n(gfx_canvas_t *c, int x, int y, const char *s, size_t len,
                   gfx_color_t col)
{
    const size_t k = (len < sizeof(s_dock.row)) ? len : sizeof(s_dock.row) - 1u;
    memcpy(s_dock.row, s, k);
    s_dock.row[k] = '\0';
    gfx_text(c, x, y, s_dock.row, UI_FONT_BAND, col, 1);
}

/**
 * @brief @p t broken at spaces into rows of @p cells from (@p x, @p y), the
 *        first @p lead bytes in @p accent and the rest in the text colour.
 *        Draws when @p c is not NULL and counts either way, so the dock
 *        is measured by the code that draws it.
 * @param c      The canvas, or NULL to count.
 * @param x      The rows' left edge.
 * @param y      The first row's top.
 * @param t      The text.
 * @param lead   The bytes at its start drawn in @p accent.
 * @param cells  The cells of a row.
 * @param accent The colour of the lead.
 * @return The rows.
 */
static int wrap(gfx_canvas_t *c, int x, int y, const char *t, size_t lead,
                int cells, gfx_color_t accent)
{
    int rows = 0;
    const char *at = t;
    while (*at != '\0') {
        const size_t len = ui_help_row_len(at, cells);
        if (c != NULL) {
            const size_t done = (size_t)(at - t);
            const size_t acc = (done >= lead) ? 0u
                               : (lead - done < len) ? lead - done : len;
            if (acc > 0u) {
                text_n(c, x, y + rows * PITCH, at, acc, accent);
            }
            size_t rest = acc;
            while (rest < len && at[rest] == ' ') {
                ++rest;
            }
            if (rest < len) {
                text_n(c, x + 10 * cells_n(at, rest), y + rows * PITCH,
                       at + rest, len - rest, UI_TEXT);
            }
        }
        ++rows;
        at += len;
        while (*at == ' ') {
            ++at;
        }
    }
    return rows;
}

/**
 * @brief Item @p i of @p p as the dock shows it, label first, into s_dock.text.
 * @param p The page.
 * @param i The item.
 * @return The label's bytes at its start.
 */
static size_t item_text(const ui_help_page_t *p, int i)
{
    const char *label = (p->item[i].label != NULL) ? p->item[i].label : "";
    snprintf(s_dock.text, sizeof(s_dock.text), "%s  %s", label,
             ui_tr(p->item[i].text));
    return strlen(label);
}

int ui_help_item_rows(const ui_help_page_t *p, int i)
{
    if (p == NULL || i < 0 || i >= p->count || i >= UI_HELP_ITEMS) {
        return 0;
    }
    const size_t lead = item_text(p, i);
    return wrap(NULL, 0, 0, s_dock.text, lead, CELLS, 0);
}

/**
 * @brief The items' first row's top: under the header, and under the
 *        ARMED note when it shows.
 * @param note The note shows.
 * @return The panel y.
 */
static int items_top(bool note)
{
    int y = DOCK_Y + HEAD_H + ITEM_GAP;
    if (note) {
        y += wrap(NULL, 0, 0, TR(HG_ARMED_NOTE), 0, CELLS_FULL, 0) * PITCH
             + ITEM_GAP;
    }
    return y;
}

int ui_help_text_bottom(const ui_help_page_t *p, bool note)
{
    int y = items_top(note);
    for (int i = 0; p != NULL && i < p->count && i < UI_HELP_ITEMS; ++i) {
        y += ((i > 0) ? ITEM_GAP : 0) + ui_help_item_rows(p, i) * PITCH;
    }
    return y;
}

int ui_help_text_limit(void) { return WEB_Y - ITEM_GAP; }

uint32_t ui_help_dock_key(const ui_help_page_t *p, int n, int count,
                          bool note, ui_help_hit_t btn)
{
    uint32_t h = 2166136261u;
    const int head[7] = { n, count, (int)note, (int)btn, (int)ui_theme_get(),
                          (int)ui_text_language(),
                          (p != NULL) ? (int)p->side : -1 };
    for (int k = 0; k < 7; ++k) {
        h = fnv_int(h, head[k]);
    }
    if (p == NULL) {
        return h;
    }
    h = fnv_int(h, (int)p->title);
    for (int i = 0; i < p->count && i < UI_HELP_ITEMS; ++i) {
        const char *label = (p->item[i].label != NULL) ? p->item[i].label
                                                       : "";
        h = fnv(h, label, strlen(label) + 1u);
        h = fnv_int(h, (int)p->item[i].text);
    }
    return h;
}

static uint32_t marks_rects_key(const ui_help_page_t *p)
{
    uint32_t h = 2166136261u;
    if (p == NULL) {
        return h;
    }
    h = fnv_int(fnv_int(h, (int)p->side), (int)p->count);
    for (int i = 0; i < p->count && i < UI_HELP_ITEMS; ++i) {
        const gfx_rect_t r = p->item[i].rect;
        h = fnv_int(fnv_int(fnv_int(fnv_int(h, r.x), r.y), r.w), r.h);
        if (p->item[i].at != UI_HELP_AT_LEFT) {
            h = fnv_int(h, (int)p->item[i].at);
        }
    }
    return h;
}

uint32_t ui_help_marks_key(const ui_help_page_t *p)
{
    uint32_t h = marks_rects_key(p);
    for (int i = 0; p != NULL && i < p->count && i < UI_HELP_ITEMS; ++i) {
        const gfx_rect_t b = ui_help_badge_rect(p, i);
        h = fnv_int(fnv_int(h, b.x), b.y);
    }
    return h;
}

/**
 * @brief A badge: a 28px disc in the dark text colour of the bright fills
 *        with a 24px accent disc inside and @p num in the dark text.  The
 *        dark ring parts it from an accent fill under it, such as a lit
 *        button, and the accent disc from a dark one.
 * @param c   The canvas.
 * @param r   The badge's rect.
 * @param num The number, 1 to UI_HELP_ITEMS.
 */
static void badge(gfx_canvas_t *c, gfx_rect_t r, int num)
{
    const char d[2] = { (char)('0' + num), '\0' };
    gfx_fill_circle(c, r.x + BADGE / 2, r.y + BADGE / 2, BADGE / 2,
                    UI_TEXT_ON_LIGHT);
    gfx_fill_circle(c, r.x + BADGE / 2, r.y + BADGE / 2,
                    BADGE / 2 - BADGE_RING, UI_ACCENT);
    gfx_text_in(c, r, d, UI_FONT_BAND, UI_TEXT_ON_LIGHT, 1,
                GFX_ALIGN_CENTER);
}

void ui_help_render_dock(gfx_canvas_t *c, const ui_help_page_t *p, int n,
                         int count, bool note, ui_help_hit_t btn)
{
    if (c == NULL || p == NULL) {
        return;
    }
    const gfx_rect_t col = column_rect(p->side);
    gfx_fill_rect(c, col.x, col.y, col.w, col.h, UI_BG);
    const gfx_rect_t d = ui_help_dock_rect(p->side);
    ui_panel(c, d, ui_tr(p->title), UI_ACCENT);

    char num[16];
    snprintf(num, sizeof(num), "%d / %d", n + 1, count);
    gfx_text(c, d.x + DOCK_W - PAD - gfx_text_width(UI_FONT_BAND, num, 1),
             d.y + 8, num, UI_FONT_BAND, UI_TEXT_DIM, 1);

    const int x = d.x + PAD;
    if (note) {
        (void)wrap(c, x, d.y + HEAD_H + ITEM_GAP, TR(HG_ARMED_NOTE),
                   strlen(TR(HG_ARMED_NOTE)), CELLS_FULL, UI_WARN);
    }
    int y = items_top(note);
    for (int i = 0; i < p->count && i < UI_HELP_ITEMS; ++i) {
        badge(c, gfx_rect_make(x, y - (BADGE - 20) / 2, BADGE, BADGE),
              i + 1);
        const size_t lead = item_text(p, i);
        y += wrap(c, x + TEXT_DX, y, s_dock.text, lead, CELLS, UI_ACCENT) * PITCH
             + ITEM_GAP;
    }
    (void)wrap(c, x, WEB_Y, TR(HG_WEB), 0, CELLS_FULL, 0);

    ui_button(c, ui_help_button_rect(p->side, UI_HELP_HIT_CLOSE),
              TR(FM_CLOSE), UI_PANEL_HI, btn == UI_HELP_HIT_CLOSE, true);
    ui_help_render_nav(c, n, count, btn);
}

void ui_help_render_nav(gfx_canvas_t *c, int n, int count, ui_help_hit_t btn)
{
    if (c == NULL) {
        return;
    }
    static const ui_text_id_t k_btn[2] = { TX_LOG_PREV, TX_LOG_NEXT };
    const bool on[2] = { n > 0, n + 1 < count };
    for (int k = 0; k < 2; ++k) {
        const ui_help_hit_t h = (ui_help_hit_t)(UI_HELP_HIT_PREV + k);
        ui_button(c, ui_help_button_rect(UI_HELP_DOCK_LEFT, h),
                  ui_tr(k_btn[k]), UI_PANEL_HI, on[k] && btn == h, on[k]);
    }
}

/**
 * @brief The four corners of @p r as brackets, 2px wide, each leg
 *        CORNER px or half the side, in the accent colour.
 * @param c The canvas.
 * @param r The rect the brackets frame.
 */
static void corners(gfx_canvas_t *c, gfx_rect_t r)
{
    const int lw = (r.w / 2 < CORNER) ? r.w / 2 : CORNER;
    const int lh = (r.h / 2 < CORNER) ? r.h / 2 : CORNER;
    const int x1 = r.x + r.w - 2;
    const int y1 = r.y + r.h - 2;
    gfx_fill_rect(c, r.x, r.y, lw, 2, UI_ACCENT);
    gfx_fill_rect(c, r.x, r.y, 2, lh, UI_ACCENT);
    gfx_fill_rect(c, r.x + r.w - lw, r.y, lw, 2, UI_ACCENT);
    gfx_fill_rect(c, x1, r.y, 2, lh, UI_ACCENT);
    gfx_fill_rect(c, r.x, y1, lw, 2, UI_ACCENT);
    gfx_fill_rect(c, r.x, r.y + r.h - lh, 2, lh, UI_ACCENT);
    gfx_fill_rect(c, r.x + r.w - lw, y1, lw, 2, UI_ACCENT);
    gfx_fill_rect(c, x1, r.y + r.h - lh, 2, lh, UI_ACCENT);
}

void ui_help_render_marks(gfx_canvas_t *c, const ui_help_page_t *p)
{
    if (c == NULL || p == NULL) {
        return;
    }
    const gfx_rect_t keep = gfx_clip_get(c);
    const gfx_rect_t band = gfx_rect_make(0, 0, PANEL_W, UI_BAND_H);
    const gfx_rect_t live = ui_help_live_rect(p->side);
    for (int i = 0; i < p->count && i < UI_HELP_ITEMS; ++i) {
        const gfx_rect_t r = p->item[i].rect;
        const bool in_band = r.y < 0;
        const int y = r.y + UI_BAND_H;
        gfx_clip_set(c, keep);
        if (gfx_clip_intersect(c, in_band ? band : live)) {
            corners(c, gfx_rect_make(r.x - OUTLINE, y - OUTLINE,
                                     r.w + 2 * OUTLINE, r.h + 2 * OUTLINE));
        }
        gfx_clip_set(c, keep);
        if (gfx_clip_intersect(c, live)) {
            badge(c, ui_help_badge_rect(p, i), i + 1);
        }
    }
    gfx_clip_set(c, keep);
}
