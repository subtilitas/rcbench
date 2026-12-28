/**
 * @file
 * @brief The servo node's BOND screen (node_srv_bscr.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_bscr.h"

#include <stdio.h>
#include <string.h>

#include "node_srv_menu.h"

/** @brief The screen's colours. @{ */
#define C_BG    NUI_C_BG               /**< the screen */
#define C_KEY   NUI_C_KEY              /**< a button's face */
#define C_TEXT  NUI_C_TEXT             /**< text */
#define C_DIM   NUI_C_DIM              /**< second texts */
#define C_RED   NUI_C_ON               /**< FAILED, NO */
#define C_STOP  NUI_C_STOP             /**< ALL OFF's face */
#define C_AMBER NUI_C_WARN             /**< the window, unbonded */
#define C_INK   NUI_C_INK              /**< words on red */
#define C_GREEN NUI_C_OK               /**< bonded, PAIRED */
#define C_HOLD  NUI_C_ACCENT           /**< PAIR, a hold's bar */
/** @} */

#define ROW_Y0    28  /**< the first row's top, px */
#define ROW_PITCH 18  /**< between rows' tops, px */
#define LABEL_X   10  /**< a label's left edge, px */
#define VALUE_X  120  /**< a value's left edge, px */

gfx_rect_t nbs_off_rect(const nss_model_t *m)
{
    return m->rail_asked || m->ports_on ? nui_foot_rect(2, NSS_FOOT_H)
                                        : gfx_rect_make(0, 0, 0, 0);
}

/**
 * @brief Whether a point is on ALL OFF.
 * @param m The model.  @param x Screen px.  @param y Screen px.
 * @return true on it.
 */
static bool on_off(const nss_model_t *m, int x, int y)
{
    const gfx_rect_t r = nbs_off_rect(m);
    return r.w > 0 && nss_in_zone(r, x, y);
}

bool nbs_comparing(const nss_model_t *m)
{
    return m->bond.st == NBD_P_COMPARE;
}

gfx_rect_t nbs_btn_rect(const nss_model_t *m, int b)
{
    const int x0 = (NSS_W - 3 * NBS_BTN_W - 2 * NBS_BTN_GAP) / 2;
    if (nbs_comparing(m)) {
        if (b == NBS_B_PAIR) {
            return gfx_rect_make(x0, NBS_BTN_Y, 2 * NBS_BTN_W + NBS_BTN_GAP, NBS_BTN_H);
        }
        if (b == NBS_B_FORGET) {
            return gfx_rect_make(x0 + 2 * (NBS_BTN_W + NBS_BTN_GAP), NBS_BTN_Y,
                                 NBS_BTN_W, NBS_BTN_H);
        }
        return gfx_rect_make(0, 0, 0, 0);
    }
    if (b < 0 || b >= NBS_B_COUNT) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    /* PAIR and FORGET ALL, then the wide APP MODE switch whose word is a
     * verb: SWITCH APP MODE OFF. */
    static const uint8_t k_w[NBS_B_COUNT] = { 80, 80, 140 };
    int x = x0;
    for (int i = 0; i < b; ++i) {
        x += k_w[i] + NBS_BTN_GAP;
    }
    return gfx_rect_make(x, NBS_BTN_Y, k_w[b], NBS_BTN_H);
}

/**
 * @brief The button under a point.
 * @param m The model.  @param x Screen px.  @param y Screen px.
 * @return nbs_btn_t, or -1.
 */
static int hit(const nss_model_t *m, int x, int y)
{
    for (int b = 0; b < NBS_B_COUNT; ++b) {
        const gfx_rect_t r = nbs_btn_rect(m, b);
        if (r.w > 0 && nss_in_zone(r, x, y)) {
            return b;
        }
    }
    return -1;
}

uint8_t nbs_hold_on(const nss_model_t *m, int x, int y)
{
    if (on_off(m, x, y)) {
        return NSS_HOLD_NONE;   /* ALL OFF acts on the press */
    }
    const int b = hit(m, x, y);
    if (nbs_comparing(m)) {
        return b == NBS_B_PAIR ? (uint8_t)NSS_HOLD_B_SAME : (uint8_t)NSS_HOLD_NONE;
    }
    if (m->bond.st == NBD_P_WAIT) {
        return NSS_HOLD_NONE;
    }
    switch (b) {
    case NBS_B_PAIR:   return NSS_HOLD_B_PAIR;
    case NBS_B_FORGET: return NSS_HOLD_B_FORGET;
    case NBS_B_APP:    return NSS_HOLD_B_APP;
    default:           return NSS_HOLD_NONE;
    }
}

nss_act_t nbs_act(const nss_model_t *m, nss_ev_t ev, int x, int y)
{
    const bool busy = nbs_comparing(m) || m->bond.st == NBD_P_WAIT;
    if (ev == NSS_EV_PRESS && on_off(m, x, y)) {
        /* In every pairing state, as the overview's RAIL OFF. */
        return NSS_ACT_ALL_OFF;
    }
    if (ev == NSS_EV_PRESS) {
        /* NO refuses on the press, as an OFF does. */
        return nbs_comparing(m) && hit(m, x, y) == NBS_B_FORGET ? NSS_ACT_BOND_NO
                                                                 : NSS_ACT_NONE;
    }
    if (ev != NSS_EV_HOLD) {
        return NSS_ACT_NONE;
    }
    switch (m->hold_on) {
    case NSS_HOLD_B_SAME:   return nbs_comparing(m) ? NSS_ACT_BOND_SAME : NSS_ACT_NONE;
    case NSS_HOLD_B_PAIR:   return busy ? NSS_ACT_NONE : NSS_ACT_BOND_PAIR;
    case NSS_HOLD_B_FORGET: return busy ? NSS_ACT_NONE : NSS_ACT_BOND_FORGET;
    case NSS_HOLD_B_APP:    return busy ? NSS_ACT_NONE : NSS_ACT_BOND_APP;
    default:                return NSS_ACT_NONE;
    }
}

/**
 * @brief FNV-1a over bytes.
 * @param h The hash so far.  @param p The bytes.  @param n Their count.
 * @return The hash.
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
 * @brief The bar of a button's hold.
 * @param m The model.  @param hold The button's nss_hold_t.
 * @return Per mille.
 */
static uint16_t bar_of(const nss_model_t *m, uint8_t hold)
{
    return m->hold_on == hold ? m->hold_pm : 0u;
}

uint32_t nbs_sum(const nss_model_t *m)
{
    uint32_t h = 2166136261u;
    const bool fr = nss_free_runs(m);
    h = fnv(h, &fr, sizeof fr);
    h = fnv(h, &m->lang, 1u);
    h = fnv(h, &m->bond.st, 1u);
    h = fnv(h, &m->bond.num, sizeof m->bond.num);
    h = fnv(h, &m->bond.secs, 1u);
    h = fnv(h, &m->bond.bonds, 1u);
    h = fnv(h, &m->bond.link, 1u);
    h = fnv(h, &m->bond.app_mode, sizeof m->bond.app_mode);
    h = fnv(h, &m->bond.app_note, 1u);
    h = fnv(h, &m->rail_asked, sizeof m->rail_asked);
    h = fnv(h, &m->ports_on, sizeof m->ports_on);
    h = fnv(h, &m->ui.back_down, sizeof m->ui.back_down);
    const uint16_t pm = m->hold_on >= NSS_HOLD_B_PAIR ? m->hold_pm : 0u;
    h = fnv(h, &m->hold_on, 1u);
    return fnv(h, &pm, sizeof pm);
}

/**
 * @brief A row: the label, then the value.
 * @param c The canvas.  @param i The row.  @param label The label.
 * @param value The value.  @param col The value's colour.
 */
static void row(gfx_canvas_t *c, int i, const char *label, const char *value,
                gfx_color_t col)
{
    const int y = ROW_Y0 + i * ROW_PITCH;
    (void)gfx_text(c, LABEL_X, y + 2, label, &gfx_font_6x12, C_DIM, 1);
    (void)gfx_text(c, VALUE_X, y + 2, value, &gfx_font_6x12, col, 1);
}

/**
 * @brief A button: its word, `HOLD 2s` under it for a hold, the hold's bar.
 * @param c The canvas.  @param r Its box.  @param word Its word.
 * @param hint The line under it, or NULL.  @param pm The hold's bar.
 * @param ink The colour of its word and of the bar.
 */
static void button(gfx_canvas_t *c, gfx_rect_t r, const char *word, const char *hint,
                   uint16_t pm, gfx_color_t ink)
{
    nui_key(c, gfx_rect_make(r.x + 1, r.y + 1, r.w - 2, r.h - 2), C_KEY, C_KEY);
    const gfx_font_t *f = gfx_text_width(&gfx_font_8x16, word, 1) <= r.w - 6
                          ? &gfx_font_8x16 : &gfx_font_6x12;
    const int ty = hint != NULL ? r.y + 6 : r.y + (r.h - f->height) / 2;
    gfx_text_in(c, gfx_rect_make(r.x + 2, ty, r.w - 4, 18), word, f, ink, 1, GFX_ALIGN_CENTER);
    if (hint != NULL) {
        gfx_text_in(c, gfx_rect_make(r.x + 2, r.y + 26, r.w - 4, 13), hint, &gfx_font_6x12,
                    C_DIM, 1, GFX_ALIGN_CENTER);
    }
    if (pm > 0u) {
        gfx_fill_rect(c, r.x + 9, r.y + r.h - 5, (int)((uint32_t)(r.w - 18) * pm / 1000u), 3,
                      ink);
    }
}

/**
 * @brief The state area: the window, the number, the wait or the note.
 * @param c The canvas.  @param m The model.
 */
static void state_area(gfx_canvas_t *c, const nss_model_t *m)
{
    const uint8_t L = m->lang;
    const gfx_rect_t line = gfx_rect_make(4, 96, NSS_W - 8, 14);
    char t[40];
    switch (m->bond.st) {
    case NBD_P_OPEN:
        gfx_text_in(c, gfx_rect_make(4, 80, NSS_W - 8, 14), nss_text(NSS_T_B_WINDOW, L),
                    &gfx_font_6x12, C_AMBER, 1, GFX_ALIGN_CENTER);
        (void)snprintf(t, sizeof t, "%us", (unsigned)m->bond.secs);
        gfx_text_in(c, gfx_rect_make(4, 93, NSS_W - 8, 36), t, &gfx_font_20x36, C_AMBER, 1,
                    GFX_ALIGN_CENTER);
        break;
    case NBD_P_COMPARE: {
        (void)snprintf(t, sizeof t, "%s  %us", nss_text(NSS_T_B_SAME_Q, L),
                       (unsigned)m->bond.secs);
        gfx_text_in(c, gfx_rect_make(4, 80, NSS_W - 8, 14), t, &gfx_font_6x12, C_TEXT, 1,
                    GFX_ALIGN_CENTER);
        const unsigned n = (unsigned)(m->bond.num % 1000000u);
        (void)snprintf(t, sizeof t, "%03u %03u", n / 1000u, n % 1000u);
        gfx_text_in(c, gfx_rect_make(4, 93, NSS_W - 8, 36), t, &gfx_font_20x36, C_TEXT, 1,
                    GFX_ALIGN_CENTER);
        break;
    }
    case NBD_P_WAIT:
        gfx_text_in(c, line, nss_text(NSS_T_B_WAIT, L), &gfx_font_6x12, C_AMBER, 1,
                    GFX_ALIGN_CENTER);
        break;
    case NBD_P_PAIRED:
        gfx_text_in(c, gfx_rect_make(4, 94, NSS_W - 8, 20), nss_text(NSS_T_B_PAIRED, L),
                    &gfx_font_8x16, C_GREEN, 1, GFX_ALIGN_CENTER);
        break;
    case NBD_P_FAILED:
        gfx_text_in(c, gfx_rect_make(4, 94, NSS_W - 8, 20), nss_text(NSS_T_B_FAILED, L),
                    &gfx_font_8x16, C_RED, 1, GFX_ALIGN_CENTER);
        break;
    case NBD_P_FULL:
        gfx_text_in(c, line, nss_text(NSS_T_B_FULL, L), &gfx_font_6x12, C_AMBER, 1,
                    GFX_ALIGN_CENTER);
        break;
    default:
        /* An APP MODE not stored goes before what it lets a bond do without
         * this screen. */
        if (m->bond.app_note != NBD_APP_KEPT) {
            gfx_text_in(c, line,
                        nss_text(m->bond.app_note == NBD_APP_UNREAD
                                     ? NSS_T_B_APP_UNREAD : NSS_T_B_APP_UNSAVED, L),
                        &gfx_font_6x12, C_RED, 1, GFX_ALIGN_CENTER);
        } else if (nss_free_runs(m)) {
            gfx_text_in(c, line, nss_text(NSS_T_B_FREE, L), &gfx_font_6x12, C_AMBER, 1,
                        GFX_ALIGN_CENTER);
        }
        break;
    }
}

void nbs_draw(gfx_canvas_t *c, const nss_model_t *m)
{
    const uint8_t L = m->lang;
    gfx_fill_rect(c, 0, NSS_BAND_H, NSS_W, NSS_H - NSS_BAND_H, C_BG);
    char v[24];
    (void)snprintf(v, sizeof v, "%u / %u", (unsigned)m->bond.bonds,
                   (unsigned)NBD_BONDS_MAX);
    row(c, 0, nss_text(NSS_T_B_BONDS, L), v, C_TEXT);
    const uint8_t link = m->bond.link;
    row(c, 1, nss_text(NSS_T_B_LINK, L),
        nss_text(link == NODE_BOND_LINK_BONDED ? NSS_T_BONDED
                 : link == NODE_BOND_LINK_OPEN ? NSS_T_B_OPEN : NSS_T_B_NONE, L),
        link == NODE_BOND_LINK_BONDED ? C_GREEN
        : link == NODE_BOND_LINK_OPEN ? C_AMBER : C_DIM);
    row(c, 2, nss_text(NSS_T_B_APP, L),
        nss_text(m->bond.app_mode ? NSS_T_B_APP_ON : NSS_T_B_APP_OFF, L),
        m->bond.app_note != NBD_APP_KEPT ? C_RED
        : m->bond.app_mode ? C_GREEN : C_AMBER);
    state_area(c, m);
    const gfx_rect_t off = nbs_off_rect(m);
    if (off.w > 0) {
        nui_button(c, off, nss_text(NSS_T_B_ALL_OFF, L), &gfx_font_10x20, C_STOP, C_INK);
    }
    const char *hold = nss_text(NSS_T_B_HOLD, L);
    if (nbs_comparing(m)) {
        button(c, nbs_btn_rect(m, NBS_B_PAIR), nss_text(NSS_T_B_SAME, L), hold,
               bar_of(m, NSS_HOLD_B_SAME), C_GREEN);
        button(c, nbs_btn_rect(m, NBS_B_FORGET), nss_text(NSS_T_B_NO, L), NULL, 0u, C_RED);
        nsm_draw_back(c, m);
        return;
    }
    const bool wait = m->bond.st == NBD_P_WAIT;
    button(c, nbs_btn_rect(m, NBS_B_PAIR), nss_text(NSS_T_B_PAIR, L), hold,
           bar_of(m, NSS_HOLD_B_PAIR), wait ? C_DIM : C_HOLD);
    button(c, nbs_btn_rect(m, NBS_B_FORGET), nss_text(NSS_T_B_FORGET, L), hold,
           bar_of(m, NSS_HOLD_B_FORGET), wait ? C_DIM : C_RED);
    button(c, nbs_btn_rect(m, NBS_B_APP),
           nss_text(m->bond.app_mode ? NSS_T_B_SW_OFF : NSS_T_B_SW_ON, L), hold,
           bar_of(m, NSS_HOLD_B_APP), wait ? C_DIM : C_TEXT);
    nsm_draw_back(c, m);
}
