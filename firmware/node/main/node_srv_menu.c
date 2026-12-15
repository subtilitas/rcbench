/**
 * @file node_srv_menu.c
 * @brief The servo node's MENU and its pages (node_srv_menu.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_menu.h"

#include <stdio.h>
#include <string.h>

#include "node_srv_rail.h"
#include "node_srv_uiset.h"

/** @brief The colours, as node_srv_draw.c's. @{ */
#define C_BG    GFX_RGB(3, 6, 10)      /**< the screen */
#define C_CARD  GFX_RGB(11, 22, 34)    /**< a button's face */
#define C_EDGE  GFX_RGB(29, 58, 79)    /**< a button that cannot act */
#define C_TEXT  GFX_RGB(242, 246, 250) /**< text, a button that opens a page */
#define C_DIM   GFX_RGB(127, 147, 168) /**< second texts */
#define C_AMBER GFX_RGB(255, 200, 61)  /**< a hold */
#define C_GREEN GFX_RGB(25, 230, 140)  /**< the choice in force */
/** @} */

#define ROW_Y0    30  /**< NODE INFO: the first row's top, px */
#define ROW_PITCH 24  /**< between rows' tops, px */
#define LABEL_X   10  /**< a label's left edge, px */
#define VALUE_X  120  /**< a value's left edge, px */

_Static_assert(NSM_ROW_H >= NSS_TAP_MIN && NSM_L_H >= NSS_TAP_MIN
               && NSM_BR_W >= NSS_TAP_MIN && NSM_BR_H >= NSS_TAP_MIN,
               "every button is a finger tall and wide");
_Static_assert(NSM_ROW_Y0 + 2 * NSM_PITCH + NSM_ROW_H <= NSS_H - 4,
               "MENU's rows end 4px over the foot");

bool nss_band_hit(const nss_model_t *m, int x, int y)
{
    return !m->ask && x >= 0 && x < NSS_BB_ZONE_W && y >= 0 && y < NSS_BB_ZONE_H;
}

bool nsm_restart_ok(const nss_model_t *m)
{
    return m->pill == NSS_PILL_SAFE && m->data == NSS_DATA_OK && m->rail == NSR_OFF
           && !m->rail_asked && !m->ports_on;
}

gfx_rect_t nsm_btn_rect(uint8_t page, int b)
{
    switch (page) {
    case NSS_PG_MENU:
        if (b >= 0 && b < NSM_B_COUNT) {
            return gfx_rect_make(4 + (b % 2) * (NSM_COL_W + 4), NSM_ROW_Y0 + (b / 2) * NSM_PITCH,
                                 NSM_COL_W, NSM_ROW_H);
        }
        break;
    case NSS_PG_LANG:
        if (b >= 0 && b < NSS_LANG_COUNT) {
            return gfx_rect_make(4, NSM_ROW_Y0 + b * NSM_L_PITCH, NSS_W - 8, NSM_L_H);
        }
        break;
    case NSS_PG_BRIGHT:
        if (b >= 0 && b < NSM_BR_COUNT) {
            return gfx_rect_make(b == NSM_BR_DOWN ? 4 : NSS_W - 4 - NSM_BR_W, NSM_BR_Y,
                                 NSM_BR_W, NSM_BR_H);
        }
        break;
    default:
        break;
    }
    return gfx_rect_make(0, 0, 0, 0);
}

/**
 * @brief The button of the page shown under a point.
 * @param m The model.  @param x Screen px.  @param y Screen px.
 * @return Its index, or -1.
 */
static int hit(const nss_model_t *m, int x, int y)
{
    const uint8_t pg = m->ui.page;
    const int n = pg == NSS_PG_MENU ? NSM_B_COUNT : pg == NSS_PG_LANG ? NSS_LANG_COUNT
                  : pg == NSS_PG_BRIGHT ? NSM_BR_COUNT : 0;
    for (int b = 0; b < n; ++b) {
        if (nss_in_zone(nsm_btn_rect(pg, b), x, y)) {
            return b;
        }
    }
    return -1;
}

/**
 * @brief Whether BRIGHTNESS's button steps: - above 25%, + under 100%.
 * @param m The model.  @param b nsm_bright_btn_t.
 * @return true when it acts.
 */
static bool bright_steps(const nss_model_t *m, int b)
{
    return nsu_bright_step(m->ui.bright, b == NSM_BR_UP) != m->ui.bright;
}

uint8_t nsm_hold_on(const nss_model_t *m, int x, int y)
{
    if (m->ui.page != NSS_PG_MENU) {
        return NSS_HOLD_NONE;
    }
    switch (hit(m, x, y)) {
    case NSM_B_PEAKS:
        return NSS_HOLD_PEAKS;
    case NSM_B_RESTART:
        return nsm_restart_ok(m) ? (uint8_t)NSS_HOLD_RESTART : (uint8_t)NSS_HOLD_NONE;
    default:
        return NSS_HOLD_NONE;
    }
}

nss_act_t nsm_act(const nss_model_t *m, nss_ev_t ev, int x, int y, int *k)
{
    if (ev == NSS_EV_HOLD) {
        /* What the press was captured for (nss_press_capture()). */
        if (m->hold_on == NSS_HOLD_PEAKS) {
            return NSS_ACT_RESET_PEAKS;
        }
        return m->hold_on == NSS_HOLD_RESTART && nsm_restart_ok(m) ? NSS_ACT_RESTART
                                                                   : NSS_ACT_NONE;
    }
    if (ev != NSS_EV_TAP) {
        return NSS_ACT_NONE;
    }
    const int b = hit(m, x, y);
    if (b < 0) {
        return NSS_ACT_NONE;
    }
    switch (m->ui.page) {
    case NSS_PG_MENU: {
        static const uint8_t k_page[] = {
            [NSM_B_BOND] = NSS_PG_BOND, [NSM_B_INFO] = NSS_PG_INFO,
            [NSM_B_LANG] = NSS_PG_LANG, [NSM_B_BRIGHT] = NSS_PG_BRIGHT,
        };
        if (b > NSM_B_BRIGHT) {
            return NSS_ACT_NONE;   /* the holds: a tap does nothing */
        }
        *k = k_page[b];
        return NSS_ACT_GO;
    }
    case NSS_PG_LANG:
        *k = b;
        return NSS_ACT_LANG;
    case NSS_PG_BRIGHT:
        if (!bright_steps(m, b)) {
            return NSS_ACT_NONE;
        }
        *k = nsu_bright_step(m->ui.bright, b == NSM_BR_UP);
        return NSS_ACT_BRIGHT;
    default:
        return NSS_ACT_NONE;
    }
}

const char *nsm_title(const nss_model_t *m)
{
    static const uint8_t k_title[NSS_PG_COUNT] = {
        [NSS_PG_MAIN] = NSS_T_TITLE, [NSS_PG_MENU] = NSS_T_MENU,
        [NSS_PG_BOND] = NSS_T_B_TITLE, [NSS_PG_INFO] = NSS_T_M_INFO,
        [NSS_PG_LANG] = NSS_T_M_LANG, [NSS_PG_BRIGHT] = NSS_T_M_BRIGHT,
    };
    const uint8_t pg = m->ask || m->ui.page >= NSS_PG_COUNT ? (uint8_t)NSS_PG_MAIN : m->ui.page;
    return nss_text(k_title[pg], m->lang);
}

/* ------------------------------------------------------------------ hash */

/** @brief FNV-1a.  @param h The hash so far.  @param p The bytes.
 *  @param n Their count.  @return The hash. */
static uint32_t fnv(uint32_t h, const void *p, size_t n)
{
    const uint8_t *b = p;
    for (size_t i = 0; i < n; ++i) {
        h = (h ^ b[i]) * 16777619u;
    }
    return h;
}

uint32_t nsm_sum(const nss_model_t *m)
{
    uint32_t h = 2166136261u;
    h = fnv(h, &m->ui, sizeof m->ui);
    h = fnv(h, &m->lang, 1u);
    h = fnv(h, &m->lang_panel, 1u);
    h = fnv(h, &m->link, 1u);
    h = fnv(h, &m->board, 1u);
    h = fnv(h, &m->io_major, 1u);
    h = fnv(h, &m->io_minor, 1u);
    h = fnv(h, m->io_fw, sizeof m->io_fw);
    const bool ok = nsm_restart_ok(m);
    h = fnv(h, &ok, sizeof ok);
    const uint16_t pm = m->hold_on == NSS_HOLD_PEAKS || m->hold_on == NSS_HOLD_RESTART
                        ? m->hold_pm : 0u;
    h = fnv(h, &m->hold_on, 1u);
    return fnv(h, &pm, sizeof pm);
}

/* ------------------------------------------------------------------ draw */

/**
 * @brief A button: its word, the line under it, a hold's bar.
 * @param c The canvas.  @param r Its box.  @param word Its word.
 * @param hint The line under it, or NULL.  @param pm The hold's bar.
 * @param edge Its edge and word's colour.
 */
static void button(gfx_canvas_t *c, gfx_rect_t r, const char *word, const char *hint,
                   uint16_t pm, gfx_color_t edge)
{
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, 4, C_CARD);
    gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, 4, edge);
    const gfx_font_t *f = gfx_text_width(&gfx_font_8x16, word, 1) <= r.w - 8
                          ? &gfx_font_8x16 : &gfx_font_6x12;
    const int ty = hint != NULL ? r.y + r.h / 2 - 18 : r.y + (r.h - 18) / 2;
    gfx_text_in(c, gfx_rect_make(r.x + 2, ty, r.w - 4, 18), word, f, edge, 1,
                GFX_ALIGN_CENTER);
    if (hint != NULL) {
        gfx_text_in(c, gfx_rect_make(r.x + 2, r.y + r.h / 2 + 4, r.w - 4, 13), hint,
                    &gfx_font_6x12, C_DIM, 1, GFX_ALIGN_CENTER);
    }
    if (pm > 0u) {
        gfx_fill_rect(c, r.x + 2, r.y + r.h - 5, (int)((uint32_t)(r.w - 4) * pm / 1000u), 3,
                      C_AMBER);
    }
}

/**
 * @brief The word of a button that opens a page: the word and " >".
 * @param buf Receives it.  @param n Its size.  @param word The word.
 * @return buf.
 */
static const char *opens(char *buf, size_t n, const char *word)
{
    (void)snprintf(buf, n, "%s >", word);
    return buf;
}

/**
 * @brief The language choice's word.
 * @param set nss_lang_set_t.  @param lang The screen's language.
 * @return FROM THE PANEL, ENGLISH or DEUTSCH.
 */
static const char *lang_word(uint8_t set, uint8_t lang)
{
    return nss_text(set == NSS_LANG_EN ? NSS_T_L_EN : set == NSS_LANG_DE ? NSS_T_L_DE
                                                                         : NSS_T_L_PANEL,
                    lang);
}

/**
 * @brief MENU.
 * @param c The canvas.  @param m The model.
 */
static void draw_menu(gfx_canvas_t *c, const nss_model_t *m)
{
    const uint8_t L = m->lang;
    char w[32];
    char pct[8];
    button(c, nsm_btn_rect(NSS_PG_MENU, NSM_B_BOND), opens(w, sizeof w, nss_text(NSS_T_B_TITLE, L)),
           NULL, 0u, C_TEXT);
    button(c, nsm_btn_rect(NSS_PG_MENU, NSM_B_INFO), opens(w, sizeof w, nss_text(NSS_T_M_INFO, L)),
           NULL, 0u, C_TEXT);
    button(c, nsm_btn_rect(NSS_PG_MENU, NSM_B_LANG), opens(w, sizeof w, nss_text(NSS_T_M_LANG, L)),
           lang_word(m->ui.lang_set, L), 0u, C_TEXT);
    (void)snprintf(pct, sizeof pct, "%u%%", (unsigned)m->ui.bright);
    button(c, nsm_btn_rect(NSS_PG_MENU, NSM_B_BRIGHT),
           opens(w, sizeof w, nss_text(NSS_T_M_BRIGHT, L)), pct, 0u, C_TEXT);
    const char *hold = nss_text(NSS_T_B_HOLD, L);
    button(c, nsm_btn_rect(NSS_PG_MENU, NSM_B_PEAKS), nss_text(NSS_T_RESET_PEAKS, L), hold,
           m->hold_on == NSS_HOLD_PEAKS ? m->hold_pm : 0u, C_AMBER);
    const bool ok = nsm_restart_ok(m);
    button(c, nsm_btn_rect(NSS_PG_MENU, NSM_B_RESTART), nss_text(NSS_T_M_RESTART, L),
           ok ? hold : nss_text(NSS_T_M_NO_RESTART, L),
           ok && m->hold_on == NSS_HOLD_RESTART ? m->hold_pm : 0u, ok ? C_AMBER : C_EDGE);
}

/**
 * @brief One row of NODE INFO.
 * @param c The canvas.  @param i The row.  @param label Its label.
 * @param value Its value.
 */
static void row(gfx_canvas_t *c, int i, const char *label, const char *value)
{
    const int y = ROW_Y0 + i * ROW_PITCH;
    (void)gfx_text(c, LABEL_X, y + 2, label, &gfx_font_6x12, C_DIM, 1);
    gfx_text_in(c, gfx_rect_make(VALUE_X, y, NSS_W - VALUE_X - 4, 16), value, &gfx_font_6x12,
                C_TEXT, 1, GFX_ALIGN_LEFT);
}

/**
 * @brief NODE INFO.
 * @param c The canvas.  @param m The model.
 */
static void draw_info(gfx_canvas_t *c, const nss_model_t *m)
{
    const uint8_t L = m->lang;
    const char *none = nss_text(NSS_T_I_NONE, L);
    char v[48];
    row(c, 0, nss_text(NSS_T_I_NAME, L), m->ui.name[0] != '\0' ? m->ui.name : none);
    row(c, 1, nss_text(NSS_T_I_FW, L), m->ui.fw[0] != '\0' ? m->ui.fw : none);
    if (m->board != 0u) {
        (void)snprintf(v, sizeof v, "%u", (unsigned)m->board);
    }
    row(c, 2, nss_text(NSS_T_I_BOARD, L), m->board != 0u ? v : none);
    if (m->ui.addr_ok) {
        const uint8_t *a = m->ui.addr;
        (void)snprintf(v, sizeof v, "%02X:%02X:%02X:%02X:%02X:%02X", a[5], a[4], a[3], a[2],
                       a[1], a[0]);
    }
    row(c, 3, nss_text(NSS_T_I_ADDR, L), m->ui.addr_ok ? v : none);
    if (m->io_major != 0u) {
        (void)snprintf(v, sizeof v, "%s %u.%u  FW %u.%u.%u", nss_text(NSS_T_I_PROTO, L),
                       (unsigned)m->io_major, (unsigned)m->io_minor, (unsigned)m->io_fw[0],
                       (unsigned)m->io_fw[1], (unsigned)m->io_fw[2]);
    }
    row(c, 4, nss_text(NSS_T_I_IOMCU, L), m->io_major != 0u ? v : none);
    static const uint8_t k_link[] = {
        [NSS_LINK_STANDALONE] = NSS_T_STANDALONE, [NSS_LINK_LINKED] = NSS_T_LINKED,
        [NSS_LINK_PANEL_LOST] = NSS_T_PANEL_LOST, [NSS_LINK_STOP] = NSS_T_STOP,
        [NSS_LINK_IOMCU_LOST] = NSS_T_IOMCU_LOST,
    };
    row(c, 5, nss_text(NSS_T_I_LINK, L),
        nss_text(m->link <= NSS_LINK_IOMCU_LOST ? k_link[m->link] : NSS_T_STANDALONE, L));
    (void)snprintf(v, sizeof v, "%s (%s)",
                   nss_text(L == RCNODE_LANG_DE ? NSS_T_L_DE : NSS_T_L_EN, L),
                   lang_word(m->ui.lang_set, L));
    row(c, 6, nss_text(NSS_T_M_LANG, L), v);
}

/**
 * @brief LANGUAGE: three choices, the one in force with a filled dot.
 * @param c The canvas.  @param m The model.
 */
static void draw_lang(gfx_canvas_t *c, const nss_model_t *m)
{
    const uint8_t L = m->lang;
    for (int b = 0; b < NSS_LANG_COUNT; ++b) {
        const gfx_rect_t r = nsm_btn_rect(NSS_PG_LANG, b);
        const bool on = m->ui.lang_set == b;
        const gfx_color_t edge = on ? C_GREEN : C_TEXT;
        gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, 4, C_CARD);
        gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, 4, edge);
        const int cy = r.y + r.h / 2;
        gfx_draw_circle(c, r.x + 24, cy, 8, edge);
        if (on) {
            gfx_fill_circle(c, r.x + 24, cy, 5, C_GREEN);
        }
        (void)gfx_text(c, r.x + 44, cy - 8, lang_word((uint8_t)b, L), &gfx_font_8x16, edge, 1);
    }
    const int t = m->link != NSS_LINK_LINKED ? NSS_T_L_NO_PANEL
                  : m->lang_panel == RCNODE_LANG_DE ? NSS_T_L_NOW_DE : NSS_T_L_NOW_EN;
    gfx_text_in(c, gfx_rect_make(4, NSM_ROW_Y0 + 3 * NSM_L_PITCH + 2, NSS_W - 8, 14),
                nss_text(t, L), &gfx_font_6x12, C_DIM, 1, GFX_ALIGN_CENTER);
}

/**
 * @brief BRIGHTNESS: - and + either side of the level.
 * @param c The canvas.  @param m The model.
 */
static void draw_bright(gfx_canvas_t *c, const nss_model_t *m)
{
    static const char *const k_word[NSM_BR_COUNT] = { "-", "+" };
    for (int b = 0; b < NSM_BR_COUNT; ++b) {
        const gfx_rect_t r = nsm_btn_rect(NSS_PG_BRIGHT, b);
        const gfx_color_t edge = bright_steps(m, b) ? C_TEXT : C_EDGE;
        gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, 4, C_CARD);
        gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, 4, edge);
        gfx_text_in(c, gfx_rect_make(r.x, r.y + (r.h - 36) / 2, r.w, 36), k_word[b],
                    &gfx_font_20x36, edge, 1, GFX_ALIGN_CENTER);
    }
    char pct[8];
    (void)snprintf(pct, sizeof pct, "%u%%", (unsigned)m->ui.bright);
    const int x0 = 4 + NSM_BR_W;
    gfx_text_in(c, gfx_rect_make(x0, NSM_BR_Y + (NSM_BR_H - 36) / 2, NSS_W - 2 * x0, 36), pct,
                &gfx_font_20x36, C_TEXT, 1, GFX_ALIGN_CENTER);
    char range[24];
    (void)snprintf(range, sizeof range, "%u%% - %u%%", (unsigned)NSU_BRIGHT_MIN,
                   (unsigned)NSU_BRIGHT_MAX);
    gfx_text_in(c, gfx_rect_make(4, NSM_BR_Y + NSM_BR_H + 16, NSS_W - 8, 14), range,
                &gfx_font_6x12, C_DIM, 1, GFX_ALIGN_CENTER);
}

void nsm_draw(gfx_canvas_t *c, const nss_model_t *m)
{
    gfx_fill_rect(c, 0, NSS_BAND_H, NSS_W, NSS_H - NSS_BAND_H, C_BG);
    switch (m->ui.page) {
    case NSS_PG_MENU:
        draw_menu(c, m);
        break;
    case NSS_PG_INFO:
        draw_info(c, m);
        break;
    case NSS_PG_LANG:
        draw_lang(c, m);
        break;
    case NSS_PG_BRIGHT:
        draw_bright(c, m);
        break;
    default:
        break;
    }
}
