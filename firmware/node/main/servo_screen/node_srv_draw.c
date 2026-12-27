/**
 * @file
 * @brief The servo node's screen drawn onto a gfx canvas (node_srv_draw.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_draw.h"

#include "link_pages_control.h"
#include "node_srv_bscr.h"
#include "node_srv_menu.h"
#include "node_srv_rail.h"
#include "node_srv_spl.h"
#include "nui.h"
#include "ui_theme.h"

#include <stdio.h>
#include <string.h>

/** @brief The colours, those of the mock-up. @{ */
#define C_BG    GFX_RGB(3, 6, 10)      /**< the screen */
#define C_BAND  GFX_RGB(10, 20, 32)    /**< the band */
#define C_CARD  GFX_RGB(11, 22, 34)    /**< tiles and graph */
#define C_EDGE  GFX_RGB(29, 58, 79)    /**< the graph's edge, the SAFE pill */
#define C_GRID  GFX_RGB(22, 40, 58)    /**< gridlines */
#define C_TEXT  GFX_RGB(242, 246, 250) /**< text */
#define C_DIM   GFX_RGB(127, 147, 168) /**< second texts */
#define C_RED   GFX_RGB(255, 45, 85)   /**< ARMED, a lost link, what is on */
#define C_AMBER GFX_RGB(255, 200, 61)  /**< NO ACTIVE OUTPUT, PWR OFF */
#define C_GREEN GFX_RGB(25, 230, 140)  /**< LINKED, a key that switches on */
#define C_CYAN  GFX_RGB(0, 229, 255)   /**< PASS-THROUGH */
#define C_INK   GFX_RGB(3, 20, 26)     /**< text on amber and red */
#define BOLT_W 10                      /**< bolt()'s room before a word */
#define C_AMP   nui_color(UI_C_CURR)   /**< amperes */
/** @} */

/** @brief The traces' colours, S1 to S9. */
static const gfx_color_t k_trace[NSB_OUTS] = {
    GFX_RGB(0, 229, 255),   GFX_RGB(255, 200, 61),  GFX_RGB(25, 230, 140),
    GFX_RGB(255, 122, 217), GFX_RGB(167, 139, 255), GFX_RGB(255, 159, 67),
    GFX_RGB(88, 184, 255),  GFX_RGB(182, 243, 92),  GFX_RGB(255, 107, 107),
};

gfx_color_t nss_trace_color(unsigned k)
{
    return k < NSB_OUTS ? k_trace[k] : C_DIM;
}

void nss_view_init(nss_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->view = -1;
}

/* ---------------------------------------------------------------- helpers */

/** @brief FNV-1a over bytes.  @param h The hash so far.  @param p The bytes.
 *  @param n Their count.  @return The hash. */
static uint32_t fnv(uint32_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    for (size_t i = 0; i < n; ++i) {
        h = (h ^ b[i]) * 16777619u;
    }
    return h;
}

/** @brief FNV-1a over a string and its end.  @param h The hash so far.
 *  @param s The string.  @return The hash. */
static uint32_t fnv_s(uint32_t h, const char *s)
{
    return fnv(h, s, strlen(s) + 1u);
}

/**
 * @brief Draw text ending at @p right.
 * @param c The canvas.  @param right The text's right edge.  @param y Its top.
 * @param s The text.  @param f The font.  @param col Its colour.
 * @return The text's left edge.
 */
static int text_r(gfx_canvas_t *c, int right, int y, const char *s,
                  const gfx_font_t *f, gfx_color_t col)
{
    const int x = right - gfx_text_width(f, s, 1);
    (void)gfx_text(c, x, y, s, f, col, 1);
    return x;
}

/**
 * @brief The largest of the fonts given that fits @p s into @p w.
 * @param s The text.  @param w The room, px.
 * @param a The first choice.  @param b The second.  @param z The last,
 *          taken whatever it measures.
 * @return The font.
 */
static const gfx_font_t *fit(const char *s, int w, const gfx_font_t *a,
                             const gfx_font_t *b, const gfx_font_t *z)
{
    if (gfx_text_width(a, s, 1) <= w) {
        return a;
    }
    return gfx_text_width(b, s, 1) <= w ? b : z;
}

/* ------------------------------------------------------------------ band */

/**
 * @brief The band's hash.
 * @param m The model.
 * @return The hash.
 */
static uint32_t band_sum(const nss_model_t *m)
{
    uint32_t h = 2166136261u;
    h = fnv(h, &m->lang, 1u);
    h = fnv(h, &m->link, 1u);
    h = fnv(h, &m->bond.link, 1u);
    h = fnv(h, &m->pill, 1u);
    h = fnv(h, &m->ask, sizeof m->ask);
    h = fnv(h, &m->ui.page, 1u);
    const bool chan = m->view >= 0;
    h = fnv(h, &chan, sizeof chan);
    h = fnv_s(h, m->who);
    return fnv_s(h, m->note);
}

/**
 * @brief Draw the band.
 * @param c The canvas.  @param m The model.
 */
static void draw_band(gfx_canvas_t *c, const nss_model_t *m)
{
    gfx_fill_rect(c, 0, 0, NSS_W, NSS_BAND_H, C_BAND);
    /* A paired panel by its name, left of the pill, in place of BONDED. */
    const bool named = m->link == NSS_LINK_LINKED && m->who[0] != '\0';
    const int word_x = named ? NSS_PILL_X - 5 - gfx_text_width(&gfx_font_6x12, m->who, 1)
                             : NSS_LINK_X;
    const int dot_x = word_x - (NSS_LINK_X - NSS_DOT_X);
    const int room = dot_x - 6 - NSS_TITLE_X;
    if (m->note[0] != '\0') {
        const int w = NSS_PILL_X - 4 - NSS_TITLE_X;
        const gfx_font_t *f = fit(m->note, w, &gfx_font_8x16, &gfx_font_6x12, &gfx_font_6x12);
        gfx_text_in(c, gfx_rect_make(NSS_TITLE_X, 1, w, 19), m->note, f, C_AMBER, 1,
                    GFX_ALIGN_LEFT);
    } else {
        /* The word is the latch's under STOP: the panel's name goes left. */
        const char *title = m->link != NSS_LINK_LINKED && m->who[0] != '\0' ? m->who
                                                                          : nsm_title(m);
        const gfx_font_t *f = fit(title, room, &gfx_font_8x16, &gfx_font_6x12, &gfx_font_6x12);
        gfx_text_in(c, gfx_rect_make(NSS_TITLE_X, f == &gfx_font_8x16 ? 3 : 5, room, 17), title,
                    f, C_TEXT, 1, GFX_ALIGN_LEFT);
    static const uint8_t k_word[] = {
            [NSS_LINK_STANDALONE] = NSS_T_STANDALONE,
            [NSS_LINK_LINKED]     = NSS_T_LINKED,
            [NSS_LINK_PANEL_LOST] = NSS_T_PANEL_LOST,
            [NSS_LINK_STOP]       = NSS_T_STOP,
            [NSS_LINK_IOMCU_LOST] = NSS_T_IOMCU_LOST,
        };
        const uint8_t link = m->link <= NSS_LINK_IOMCU_LOST ? m->link : NSS_LINK_STANDALONE;
        const gfx_color_t dot = link == NSS_LINK_LINKED ? C_GREEN
                                : link == NSS_LINK_STANDALONE ? C_DIM : C_RED;
        gfx_fill_circle(c, dot_x, NSS_BAND_H / 2, 3, dot);
        /* A link: BONDED for a bond, APP LINK in amber for a central
         * without one (node_srv_bond.h). */
        const bool open = link == NSS_LINK_LINKED && m->bond.link == NODE_BOND_LINK_OPEN;
        const bool bonded = link == NSS_LINK_LINKED && m->bond.link == NODE_BOND_LINK_BONDED;
        const int word = bonded ? NSS_T_BONDED : open ? NSS_T_APP_LINK : k_word[link];
        (void)gfx_text(c, word_x, 5, named ? m->who : nss_text(word, m->lang), &gfx_font_6x12,
                       open ? C_AMBER : link == NSS_LINK_LINKED ? C_TEXT : dot, 1);
    }
    const uint8_t pill = m->pill;
    const gfx_color_t face = pill == NSS_PILL_ARMED ? C_RED
                             : pill == NSS_PILL_FAILSAFE ? C_AMBER : C_EDGE;
    const gfx_color_t ink = pill == NSS_PILL_SAFE ? C_TEXT : C_INK;
    const int word = pill == NSS_PILL_ARMED ? NSS_T_ARMED
                     : pill == NSS_PILL_FAILSAFE ? NSS_T_FAILSAFE : NSS_T_SAFE;
    gfx_fill_round_rect(c, NSS_PILL_X, NSS_PILL_Y, NSS_PILL_W, NSS_PILL_H, 3, face);
    gfx_text_in(c, gfx_rect_make(NSS_PILL_X, NSS_PILL_Y + 1, NSS_PILL_W, NSS_PILL_H - 1),
                nss_text(word, m->lang), &gfx_font_6x12, ink, 1, GFX_ALIGN_CENTER);
}

/* ----------------------------------------------------------------- graph */

/**
 * @brief Whether channel @p i of the model has a trace.
 * @param m The model.  @param i The index.
 * @return true for a channel that is not a throttle.
 */
static bool traced(const nss_model_t *m, unsigned i)
{
    return m->ch[i].src != NSS_SRC_THROTTLE;
}

/** @brief The rail strip's texts. */
typedef struct {
    char state[32];  /**< "RAIL ON 5.02V" */
    char why[40];    /**< the reason or the trip words, else "VIN 15.02V" */
    char amps[16];   /**< the active outputs' current together */
    bool why_red;    /**< the why is a failure's */
    bool free;       /**< a paired panel may start a run without a hold here */
} strip_t;

/**
 * @brief The rail strip's texts.
 * @param m The model.  @param s Receives them.
 */
static void strip_texts(const nss_model_t *m, strip_t *s)
{
    static const uint8_t k_state[] = { NSS_T_R_OFF, NSS_T_R_STARTING, NSS_T_R_ON,
                                       NSS_T_R_FAULT };
    memset(s, 0, sizeof *s);
    const uint8_t r = m->rail <= 3u ? m->rail : 0u;
    char v[12] = "";
    if (r == 2u && m->rail_mv_ok) {
        v[0] = ' ';
        (void)nss_fmt_v(m->rail_mv, v + 1, sizeof v - 1u);
    }
    (void)snprintf(s->state, sizeof s->state, "%s%s", nss_text(k_state[r], m->lang), v);
    if (m->rail_why[0] != '\0') {
        (void)snprintf(s->why, sizeof s->why, "%s", m->rail_why);
        s->why_red = r == 3u;
    } else if (m->vin_ok) {
        char vin[12];
        (void)nss_fmt_v(m->vin_mv, vin, sizeof vin);
        (void)snprintf(s->why, sizeof s->why, nss_text(NSS_T_VIN, m->lang), vin);
    }
    s->free = m->rail_why[0] == '\0' && m->bond.bonds != 0u && nss_free_runs(m);
    (void)nss_fmt_a(m->top_ma, s->amps, sizeof s->amps);
}

/** @brief The bolt of what is on, 7 x 11px, red.  @param c The canvas.
 *  @param x Its center.  @param y Its center. */
static void bolt(gfx_canvas_t *c, int x, int y)
{
    gfx_fill_trapezoid(c, y - 5, 6, x, x + 3, x - 3, x, C_RED);
    gfx_fill_rect(c, x - 3, y, 7, 1, C_RED);
    gfx_fill_trapezoid(c, y + 1, 5, x, x + 3, x - 2, x - 1, C_RED);
}

/** @brief A button's look. */
typedef enum {
    BTN_ON = 0,  /**< an ON: a 2s hold, green */
    BTN_ON_DIM,  /**< an ON the node will refuse: grey */
    BTN_OFF,     /**< an OFF on the press: red */
    BTN_PORT_OFF, /**< one port's OFF on the press: a red outline */
    BTN_NONE,    /**< no action: grey on the card */
} btn_t;

/**
 * @brief Draw a button.
 * @param c The canvas.  @param r Its box.  @param t Its text.
 * @param look btn_t.  @param pm Its hold's progress, per mille.
 */
static void draw_button(gfx_canvas_t *c, gfx_rect_t r, const char *t, int look,
                        uint16_t pm)
{
    const gfx_color_t face = look == BTN_OFF ? C_RED : C_CARD;
    const gfx_color_t edge = look == BTN_OFF || look == BTN_PORT_OFF ? C_RED : look == BTN_ON ? C_GREEN : C_EDGE;
    const gfx_color_t ink = look == BTN_OFF ? C_INK : look == BTN_PORT_OFF ? C_RED : look == BTN_ON ? C_GREEN : C_DIM;
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, 4, face);
    gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, 4, edge);
    const int room = r.w - 6;
    const char *cut = NULL;
    if (r.h >= NSS_TAP_MIN && gfx_text_width(&gfx_font_6x12, t, 1) > room) {
        /* A finger-tall button breaks a long word at its colon, else at
         * its last space: `HOLD 2s:` over `RAIL ON`. */
        cut = strchr(t, ':');
        if (cut == NULL) {
            cut = strrchr(t, ' ');
        }
    }
    if (cut == NULL) {
        const gfx_font_t *f = fit(t, room, &gfx_font_8x16, &gfx_font_6x12, &gfx_font_6x12);
        gfx_text_in(c, gfx_rect_make(r.x + 2, r.y, r.w - 4, r.h - 3), t, f, ink, 1,
                    GFX_ALIGN_CENTER);
    } else {
        char a[24];
        const size_t n = (size_t)(cut - t) + (*cut == ':' ? 1u : 0u);
        (void)snprintf(a, sizeof a, "%.*s", (int)(n < sizeof a ? n : sizeof a - 1u), t);
        const char *b = cut + 1;
        while (*b == ' ') {
            ++b;
        }
        const gfx_font_t *fa = fit(a, room, &gfx_font_8x16, &gfx_font_6x12, &gfx_font_6x12);
        const gfx_font_t *fb = fit(b, room, &gfx_font_8x16, &gfx_font_6x12, &gfx_font_6x12);
        gfx_text_in(c, gfx_rect_make(r.x + 2, r.y + 6, r.w - 4, 18), a, fa, ink, 1,
                    GFX_ALIGN_CENTER);
        gfx_text_in(c, gfx_rect_make(r.x + 2, r.y + 24, r.w - 4, 18), b, fb, ink, 1,
                    GFX_ALIGN_CENTER);
    }
    if (pm > 0u) {
        gfx_fill_rect(c, r.x + 2, r.y + r.h - 4, (int)((uint32_t)(r.w - 4) * pm / 1000u), 3,
                      C_GREEN);
    }
}

/**
 * @brief The RAIL button's text and look.
 * @param m The model.  @param look Receives btn_t.
 * @return The text.
 */
static const char *rail_button(const nss_model_t *m, int *look)
{
    if (m->rail_asked) {
        *look = BTN_OFF;
        return nss_text(NSS_T_RAIL_OFF, m->lang);
    }
    if (m->data != NSS_DATA_OK) {
        *look = BTN_NONE;   /* no ON while the data waits or is lost */
        return nss_text(NSS_T_RAIL, m->lang);
    }
    *look = m->on_ok ? BTN_ON : BTN_ON_DIM;
    return nss_text(NSS_T_RAIL_ON, m->lang);
}

/**
 * @brief A button's hold progress: the model's while its press holds to it.
 * @param m The model.  @param on nss_hold_t of the button.
 * @return Per mille.
 */
static uint16_t button_pm(const nss_model_t *m, uint8_t on)
{
    return m->hold_on == on ? m->hold_pm : 0u;
}

/**
 * @brief The largest sample of the traced channels.
 * @param m The model.  @param t The traces.
 * @return mA, 0 or more.
 */
static int32_t largest(const nss_model_t *m, const nss_trace_t *t)
{
    int32_t hi = 0;
    for (unsigned i = 0; i < m->n; ++i) {
        if (!traced(m, i)) {
            continue;
        }
        for (unsigned s = 0; s < t->count; ++s) {
            const int32_t v = nss_trace_at(t, m->ch[i].k, s);
            hi = v > hi ? v : hi;
        }
    }
    return hi;
}

/**
 * @brief The graph's hash.
 * @param m The model.  @param t The traces.
 * @return The hash.
 */
static uint32_t graph_sum(const nss_model_t *m, const nss_trace_t *t)
{
    strip_t st;
    strip_texts(m, &st);
    int look;
    uint32_t h = fnv(2166136261u, &st, sizeof st);
    h = fnv_s(h, rail_button(m, &look));
    h = fnv(h, &look, sizeof look);
    const uint16_t pm = button_pm(m, NSS_HOLD_RAIL);
    h = fnv(h, &pm, sizeof pm);
    h = fnv(h, &m->n, 1u);
    for (unsigned i = 0; i < m->n; ++i) {
        h = fnv(h, &m->ch[i].k, 1u);
        h = fnv(h, &m->ch[i].src, 1u);
    }
    h = fnv(h, &t->count, sizeof t->count);
    return fnv(h, &t->head, sizeof t->head);
}

/**
 * @brief A current's height on the graph.
 * @param ma The current.  @param top The scale's top.  @param y0 The plot's
 *           top.  @param y1 Its foot.
 * @return The row, clamped to the plot.
 */
static int y_of(int32_t ma, int32_t top, int y0, int y1)
{
    const int32_t v = ma < 0 ? 0 : ma > top ? top : ma;
    return y1 - (int)((int64_t)v * (y1 - y0) / top);
}

/**
 * @brief A gridline's label: "0A", "0.5A", "1A", "1.5A", "15A".
 * @param ma The current.  @param buf Receives it.  @param n Its size.
 */
static void grid_label(int32_t ma, char *buf, size_t n)
{
    if (ma % 1000 == 0) {
        (void)snprintf(buf, n, "%dA", (int)(ma / 1000));
    } else {
        (void)snprintf(buf, n, "%d.%dA", (int)(ma / 1000), (int)((ma % 1000) / 100));
    }
}

/**
 * @brief Draw the graph.
 * @param c The canvas.  @param m The model.  @param t The traces.
 */
static void draw_graph(gfx_canvas_t *c, const nss_model_t *m, const nss_trace_t *t)
{
    const gfx_rect_t g = nss_graph_rect(m->n);
    gfx_fill_rect(c, g.x, g.y, g.w, g.h, C_CARD);
    gfx_draw_rect(c, g.x, g.y, g.w, g.h, C_EDGE);
    const int y0 = g.y + NSS_PLOT_TOP;
    const int y1 = g.y + g.h - NSS_PLOT_FOOT;
    const int32_t top = nss_scale_ma(largest(m, t));
    for (int q = 0; q <= 2; ++q) {
        const int32_t ma = top * q / 2;
        const int y = y_of(ma, top, y0, y1);
        char lab[16];
        grid_label(ma, lab, sizeof lab);
        gfx_hline(c, NSS_PLOT_X, y, NSS_PLOT_R - NSS_PLOT_X, C_GRID);
        (void)text_r(c, NSS_PLOT_X - 3, y - 6, lab, &gfx_font_6x12, C_DIM);
    }
    strip_t st;
    strip_texts(m, &st);
    int look;
    const char *bt = rail_button(m, &look);
    draw_button(c, nss_rail_rect(false), bt, look, button_pm(m, NSS_HOLD_RAIL));
    static const gfx_color_t k_col[] = { C_DIM, C_AMBER, C_RED, C_RED };
    const int ax = text_r(c, g.x + g.w - 4, g.y + 3, st.amps, &gfx_font_6x12, C_TEXT);
    const int in = m->rail == (uint8_t)NSR_ON ? BOLT_W : 0;
    if (in != 0) {
        bolt(c, NSS_STRIP_X + 3, g.y + 8);
    }
    gfx_text_in(c, gfx_rect_make(NSS_STRIP_X + in, g.y + 2, ax - 4 - NSS_STRIP_X - in, 12),
                st.state,
                &gfx_font_6x12, k_col[m->rail <= 3u ? m->rail : 0u], 1, GFX_ALIGN_LEFT);
    gfx_text_in(c, gfx_rect_make(NSS_STRIP_X, g.y + 14, g.x + g.w - 4 - NSS_STRIP_X, 12),
                st.why, &gfx_font_6x12, st.why_red ? C_RED : m->rail_why[0] != '\0' ? C_AMBER
                                                                         : C_DIM,
                1, GFX_ALIGN_LEFT);
    if (st.free) {
        const int fx = NSS_STRIP_X + (st.why[0] != '\0'
                                          ? gfx_text_width(&gfx_font_6x12, st.why, 1) + 12 : 0);
        gfx_text_in(c, gfx_rect_make(fx, g.y + 14, g.x + g.w - 4 - fx, 12),
                    nss_text(NSS_T_FREE, m->lang), &gfx_font_6x12, C_AMBER, 1, GFX_ALIGN_LEFT);
    }
    const int span = NSS_PLOT_R - 1 - NSS_PLOT_X;
    for (unsigned i = 0; i < m->n; ++i) {
        if (!traced(m, i)) {
            continue;
        }
        const unsigned k = m->ch[i].k;
        int px = 0;
        int py = 0;
        for (unsigned s = 0; s < t->count; ++s) {
            /* The newest sample at the right edge, 10s across. */
            const unsigned slot = NSS_TRACE_N - t->count + s;
            const int x = NSS_PLOT_X + (int)(slot * (unsigned)span / (NSS_TRACE_N - 1u));
            const int y = y_of(nss_trace_at(t, k, s), top, y0, y1);
            if (s > 0u) {
                gfx_line(c, px, py, x, y, k_trace[k]);
            }
            px = x;
            py = y;
        }
    }
}

/* ----------------------------------------------------------------- tiles */

/** @brief A tile's texts. */
typedef struct {
    char label[16];  /**< "S3 PT", "S3 D600" */
    char volt[16];   /**< "6.02V", "PWR OFF" */
    char pulse[16];  /**< "1497us", "RX LOST", "42%" */
    char amps[16];   /**< "0.42A", "12340rpm" */
    char peak[16];   /**< "PK 1.84A"; "" for a throttle */
} tile_t;

/**
 * @brief A channel's tile texts.
 * @param ch The channel.  @param lang RCNODE_LANG_*.  @param t Receives them.
 */
static void tile_texts(const nss_chan_t *ch, uint8_t lang, tile_t *t)
{
    memset(t, 0, sizeof *t);
    const char *src = ch->src == NSS_SRC_PASS ? "PT"
                      : ch->src == NSS_SRC_BENCH ? "BN"
                      : ch->src == NSS_SRC_PROG ? "PG" : ch->proto;
    (void)snprintf(t->label, sizeof t->label, "S%u %s", (unsigned)ch->k + 1u, src);
    if (ch->pwr_off) {
        (void)snprintf(t->volt, sizeof t->volt, "%s", nss_text(NSS_T_PWR_OFF, lang));
    } else if (ch->have_v) {
        (void)nss_fmt_v(ch->mv, t->volt, sizeof t->volt);
    } else {
        (void)snprintf(t->volt, sizeof t->volt, "--");
    }
    if (ch->src == NSS_SRC_THROTTLE) {
        (void)snprintf(t->pulse, sizeof t->pulse, "%u%%", (unsigned)ch->thr_pct);
        if (ch->rpm_ok) {
            (void)snprintf(t->amps, sizeof t->amps, "%lurpm", (unsigned long)ch->rpm);
        } else {
            (void)snprintf(t->amps, sizeof t->amps, "--rpm");
        }
        return;
    }
    if (ch->rx_lost) {
        (void)snprintf(t->pulse, sizeof t->pulse, "%s", nss_text(NSS_T_RX_LOST, lang));
    } else {
        (void)nss_fmt_us(ch->out_us, t->pulse, sizeof t->pulse);
    }
    if (ch->have_i) {
        (void)nss_fmt_a(ch->ma, t->amps, sizeof t->amps);
    } else {
        (void)snprintf(t->amps, sizeof t->amps, "--");
    }
    char pk[12];
    (void)nss_fmt_a(ch->peak_ma, pk, sizeof pk);
    (void)snprintf(t->peak, sizeof t->peak, nss_text(NSS_T_PK, lang), pk);
}

/**
 * @brief Draw one tile.
 * @param c The canvas.  @param r Its box.  @param ch The channel.
 * @param big The tall tile of 1 to 3 active.  @param lang RCNODE_LANG_*.
 */
static void draw_tile(gfx_canvas_t *c, gfx_rect_t r, const nss_chan_t *ch,
                      bool big, uint8_t lang)
{
    tile_t t;
    tile_texts(ch, lang, &t);
    const gfx_color_t col = k_trace[ch->k];
    const int x = r.x;
    const int y = r.y;
    const int right = r.x + r.w - 4;
    gfx_fill_rect(c, x, y, r.w, r.h, C_CARD);
    gfx_draw_rect(c, x, y, r.w, r.h, col);
    gfx_fill_rect(c, x, y, 4, r.h, col);
    const int ty = y + (big ? 3 : 2);
    /* The label and `>`: a tap opens the channel view. */
    int lw = gfx_text(c, x + 9, ty, t.label, &gfx_font_6x12, C_DIM, 1);
    lw += gfx_text(c, x + 9 + lw + 4, ty, ">", &gfx_font_6x12, C_TEXT, 1) + 4;
    const char *volt = t.volt;
    if (ch->pwr_off && right - gfx_text_width(&gfx_font_6x12, volt, 1) < x + 9 + lw + 4) {
        volt = nss_text(NSS_T_PWR_OFF_SHORT, lang);   /* "S3 BD1200" leaves no room */
    }
    (void)text_r(c, right, ty, volt, &gfx_font_6x12, ch->pwr_off ? C_AMBER : C_DIM);
    const gfx_color_t amp_col = ch->src == NSS_SRC_THROTTLE ? C_TEXT : C_AMP;
    const gfx_color_t pulse_col = ch->rx_lost ? C_AMBER : C_TEXT;
    if (big) {
        const gfx_font_t *f = fit(t.pulse, r.w - 13, &gfx_font_12x24, &gfx_font_10x20,
                                  &gfx_font_8x16);
        (void)gfx_text(c, x + 9, y + 16 + (24 - f->height) / 2, t.pulse, f, pulse_col, 1);
        const int aw = gfx_text(c, x + 9, y + 43, t.amps, &gfx_font_8x16, amp_col, 1);
        if (t.peak[0] != '\0') {
            const char *pk = t.peak;
            if (right - gfx_text_width(&gfx_font_6x12, pk, 1) < x + 9 + aw + 2) {
                pk += 3;   /* the value without "PK " */
            }
            if (right - gfx_text_width(&gfx_font_6x12, pk, 1) >= x + 9 + aw + 2) {
                (void)text_r(c, right, y + 46, pk, &gfx_font_6x12, C_DIM);
            }
        }
    } else {
        const int ax = text_r(c, right, y + 23, t.amps, &gfx_font_6x12, amp_col);
        const gfx_font_t *f = fit(t.pulse, ax - 4 - (x + 9), &gfx_font_8x16,
                                  &gfx_font_6x12, &gfx_font_6x12);
        (void)gfx_text(c, x + 9, y + 19 + (16 - f->height), t.pulse, f, pulse_col, 1);
    }
}

/**
 * @brief The tile area's hash, or the channel view's body's.
 * @param m The model.
 * @return The hash.
 */
static uint32_t tiles_sum(const nss_model_t *m)
{
    uint32_t h = fnv(2166136261u, &m->data, 1u);
    h = fnv(h, &m->lang, 1u);
    h = fnv(h, &m->n, 1u);
    h = fnv(h, &m->skipped, sizeof m->skipped);
    for (unsigned i = 0; i < m->n; ++i) {
        tile_t t;
        tile_texts(&m->ch[i], m->lang, &t);
        h = fnv(h, &t, sizeof t);
        h = fnv(h, &m->ch[i], sizeof m->ch[i]);
    }
    return h;
}

/**
 * @brief Draw the tile area.
 * @param c The canvas.  @param m The model.
 */
static void draw_tiles(gfx_canvas_t *c, const nss_model_t *m)
{
    const gfx_rect_t area = nss_tiles_rect(m->n);
    gfx_fill_rect(c, 0, area.y - 1, NSS_W, NSS_H - area.y + 1, C_BG);
    if (m->data != NSS_DATA_OK || m->n == 0u) {
        const int id = m->data == NSS_DATA_LOST ? NSS_T_LOST_AREA
                       : m->data == NSS_DATA_WAIT ? NSS_T_WAIT : NSS_T_NO_OUTPUT;
        const char *s = nss_text(id, m->lang);
        const gfx_font_t *f = fit(s, area.w - 8, &gfx_font_10x20, &gfx_font_8x16,
                                  &gfx_font_6x12);
        gfx_draw_rect(c, area.x, area.y, area.w, area.h, C_AMBER);
        gfx_text_in(c, area, s, f, C_AMBER, 1, GFX_ALIGN_CENTER);
        return;
    }
    for (unsigned i = 0; i < m->n; ++i) {
        draw_tile(c, nss_tile_rect(m->n, i), &m->ch[i], m->n <= 3u, m->lang);
    }
}

/* ---------------------------------------------------------- channel view */

/**
 * @brief The channel of the channel view.
 * @param m The model.
 * @return It; NULL when the view is the overview.
 */
static const nss_chan_t *viewed(const nss_model_t *m)
{
    for (unsigned i = 0; i < m->n; ++i) {
        if ((int)m->ch[i].k == m->view) {
            return &m->ch[i];
        }
    }
    return NULL;
}

/**
 * @brief One label and value of the channel view.
 * @param c The canvas.  @param x The left edge.  @param y The label's top.
 * @param label The label.  @param val The value.  @param col Its colour.
 */
static void cell(gfx_canvas_t *c, int x, int y, const char *label,
                 const char *val, gfx_color_t col)
{
    (void)gfx_text(c, x, y, label, &gfx_font_6x12, C_DIM, 1);
    const gfx_font_t *f = fit(val, 148, &gfx_font_10x20, &gfx_font_8x16, &gfx_font_6x12);
    (void)gfx_text(c, x, y + 13, val, f, col, 1);
}

/**
 * @brief Draw the channel view's body under the band.
 * @param c The canvas.  @param m The model.  @param ch The channel.
 */
static void draw_chan(gfx_canvas_t *c, const nss_model_t *m, const nss_chan_t *ch)
{
    const uint8_t L = m->lang;
    gfx_fill_rect(c, 0, NSS_BAND_H, NSS_W, NSS_H - NSS_BAND_H, C_BG);
    const gfx_color_t col = k_trace[ch->k];
    gfx_fill_rect(c, 0, NSS_BAND_H + 4, 4, 30, col);
    char name[16];
    if (ch->gpio != 0xFFu) {
        (void)snprintf(name, sizeof name, "S%u GP%u", (unsigned)ch->k + 1u,
                       (unsigned)ch->gpio);
    } else {
        (void)snprintf(name, sizeof name, "S%u", (unsigned)ch->k + 1u);
    }
    (void)gfx_text(c, 10, NSS_BAND_H + 7, name, &gfx_font_12x24, C_TEXT, 1);
    const char *src = ch->src == NSS_SRC_PASS ? nss_text(NSS_T_PASS, L)
                      : ch->src == NSS_SRC_BENCH ? nss_text(NSS_T_BENCH, L)
                      : ch->src == NSS_SRC_PROG ? nss_text(NSS_T_PROG, L) : ch->proto;
    (void)text_r(c, NSS_W - 8, NSS_BAND_H + 11, src, &gfx_font_8x16,
                 ch->src == NSS_SRC_PASS ? C_CYAN : C_AMBER);
    tile_t t;
    tile_texts(ch, L, &t);
    char in[12];
    char rate[12] = "--";
    char missed[12] = "--";
    char pk[12];
    char volt[12] = "--";
    (void)nss_fmt_us(ch->in_us, in, sizeof in);
    if (ch->period_us != 0u) {
        (void)snprintf(rate, sizeof rate, "%uHz",
                       (unsigned)((1000000u + ch->period_us / 2u) / ch->period_us));
    }
    if (m->measured) {
        (void)snprintf(missed, sizeof missed, "%u", (unsigned)ch->missed);
    }
    (void)nss_fmt_a(ch->peak_ma, pk, sizeof pk);
    if (ch->have_v) {
        (void)nss_fmt_v(ch->mv, volt, sizeof volt);
    }
    const bool thr = ch->src == NSS_SRC_THROTTLE;
    const int x0 = 10;
    const int x1 = 164;
    int y = NSS_CV_ROW_Y;
    cell(c, x0, y, nss_text(NSS_T_PULSE_IN, L), ch->src == NSS_SRC_PASS ? in : "--", C_TEXT);
    cell(c, x1, y, nss_text(thr ? NSS_T_THROTTLE : NSS_T_PULSE_OUT, L), t.pulse,
         ch->rx_lost ? C_AMBER : C_TEXT);
    y += NSS_CV_PITCH;
    cell(c, x0, y, nss_text(NSS_T_FRAME_RATE, L), rate, C_TEXT);
    cell(c, x1, y, nss_text(NSS_T_MISSED, L), missed, C_TEXT);
    y += NSS_CV_PITCH;
    cell(c, x0, y, nss_text(thr ? NSS_T_SPEED : NSS_T_CURRENT, L), t.amps,
         thr ? C_TEXT : C_AMP);
    char pk_label[32];
    if (m->skipped > 0u && !thr) {
        (void)snprintf(pk_label, sizeof pk_label, "%s (%lu %s)", nss_text(NSS_T_PEAK, L),
                       (unsigned long)(m->skipped > 9999u ? 9999u : m->skipped),
                       nss_text(NSS_T_SKIPPED, L));
    } else {
        (void)snprintf(pk_label, sizeof pk_label, "%s", nss_text(NSS_T_PEAK, L));
    }
    cell(c, x1, y, pk_label, thr ? "--" : pk, C_TEXT);
    y += NSS_CV_PITCH;
    cell(c, x0, y, nss_text(NSS_T_VOLTAGE, L), volt, C_TEXT);
    cell(c, x1, y, nss_text(NSS_T_PORT, L),
         nss_text(ch->pwr_off ? NSS_T_OFF : NSS_T_ON, L),
         ch->pwr_off ? C_AMBER : m->rail == (uint8_t)NSR_ON ? C_RED : C_TEXT);
    if (!ch->pwr_off && m->rail == (uint8_t)NSR_ON) {
        bolt(c, x1 + gfx_text_width(&gfx_font_10x20, nss_text(NSS_T_ON, L), 1) + BOLT_W,
             y + 23);
    }
    int look;
    const char *bt = rail_button(m, &look);
    if (look == BTN_ON || look == BTN_ON_DIM) {
        bt = nss_text(NSS_T_CV_RAIL_ON, L);
    }
    draw_button(c, nss_rail_rect(true), bt, look, button_pm(m, NSS_HOLD_RAIL));
    const int port = !ch->sw ? NSS_T_NO_SWITCH : ch->want ? NSS_T_PORT_OFF : NSS_T_PORT_ON;
    look = !ch->sw ? BTN_NONE : ch->want ? BTN_PORT_OFF : m->on_ok ? BTN_ON : BTN_ON_DIM;
    draw_button(c, nss_port_rect(), nss_text(port, L), look, button_pm(m, NSS_HOLD_PORT));
    nsm_draw_back(c, m);
}

/* --------------------------------------------------------------- ARM card */

/**
 * @brief The ARM card's line of what it arms.
 * @param roles The ARM value.
 * @return nss_text_t.
 */
static int ask_what(uint16_t roles)
{
    if (roles == LINK_ARM_ALL) {
        return NSS_T_ASK_ALL;
    }
    if (roles == LINK_ARM_ROLES) {
        return NSS_T_ASK_BOTH;
    }
    return roles == LINK_ARM_THROTTLE ? NSS_T_ASK_THR : NSS_T_ASK_SURF;
}

/**
 * @brief The ARM card's hash.
 * @param m The model.
 * @return The hash.
 */
static uint32_t ask_sum(const nss_model_t *m)
{
    const uint16_t pm = m->hold_on == NSS_HOLD_ASK ? m->hold_pm : 0u;
    uint32_t h = 2166136261u;
    h = fnv(h, &m->lang, 1u);
    h = fnv(h, &m->ask_seq, 1u);
    h = fnv(h, &m->ask_roles, sizeof m->ask_roles);
    h = fnv(h, &m->ask_accept, sizeof m->ask_accept);
    h = fnv(h, &m->ask_run, sizeof m->ask_run);
    h = fnv(h, m->ask_addr, sizeof m->ask_addr);
    h = fnv(h, &m->ask_bonded, sizeof m->ask_bonded);
    h = fnv(h, &m->ask_left_s, 1u);
    h = fnv(h, &m->rail_asked, sizeof m->rail_asked);
    return fnv(h, &pm, sizeof pm);
}

/**
 * @brief Draw the ARM card under the band.
 * @param c The canvas.  @param m The model.
 */
static void draw_ask(gfx_canvas_t *c, const nss_model_t *m)
{
    const uint8_t L = m->lang;
    const gfx_rect_t r = gfx_rect_make(NSS_GX, NSS_GY, NSS_GW, NSS_H - NSS_GY - NSS_FOOT);
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, 6, C_CARD);
    gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, 6, C_RED);
    const bool acc = m->ask_accept;
    const char *title = nss_text(acc ? NSS_T_ACC_TITLE
                                 : m->ask_run ? NSS_T_RUN_TITLE : NSS_T_ASK_TITLE, L);
    gfx_text_in(c, gfx_rect_make(r.x, r.y + 8, r.w, 20), title, &gfx_font_8x16, C_RED, 1,
                GFX_ALIGN_CENTER);
    char from[40];
    const uint8_t *a = m->ask_addr;
    (void)snprintf(from, sizeof from, "%s %02X:%02X:%02X:%02X:%02X:%02X",
                   nss_text(NSS_T_ASK_FROM, L), a[5], a[4], a[3], a[2], a[1], a[0]);
    gfx_text_in(c, gfx_rect_make(r.x, r.y + 30, r.w, 14), from, &gfx_font_6x12, C_DIM, 1,
                GFX_ALIGN_CENTER);
    /* Whether the asking central holds a bond: an unbonded one in amber. */
    gfx_text_in(c, gfx_rect_make(r.x, r.y + 44, r.w, 14),
                nss_text(m->ask_bonded ? NSS_T_ASK_BONDED : NSS_T_ASK_OPEN, L),
                &gfx_font_6x12, m->ask_bonded ? C_GREEN : C_AMBER, 1, GFX_ALIGN_CENTER);
    const char *what = nss_text(acc ? NSS_T_ACC_WHAT : ask_what(m->ask_roles), L);
    const gfx_font_t *f = fit(what, r.w - 12, &gfx_font_8x16, &gfx_font_6x12, &gfx_font_6x12);
    gfx_text_in(c, gfx_rect_make(r.x + 6, r.y + 58, r.w - 12, 20), what, f, C_TEXT, 1,
                GFX_ALIGN_CENTER);
    const gfx_rect_t b = nss_ask_hold_rect();
    const uint16_t pm = m->hold_on == NSS_HOLD_ASK ? m->hold_pm : 0u;
    gfx_fill_round_rect(c, b.x, b.y, b.w, b.h, 6, C_BG);
    gfx_draw_round_rect(c, b.x, b.y, b.w, b.h, 6, C_GREEN);
    gfx_text_in(c, gfx_rect_make(b.x, b.y, b.w, b.h - 6),
                nss_text(acc ? NSS_T_ACC_HOLD : NSS_T_ASK_HOLD, L),
                &gfx_font_8x16, C_GREEN, 1, GFX_ALIGN_CENTER);
    if (pm > 0u) {
        gfx_fill_rect(c, b.x + 3, b.y + b.h - 7, (int)((uint32_t)(b.w - 6) * pm / 1000u), 4,
                      C_GREEN);
    }
    char foot[40];
    (void)snprintf(foot, sizeof foot, "%s  %us", nss_text(NSS_T_ASK_CANCEL, L),
                   (unsigned)m->ask_left_s);
    gfx_text_in(c, gfx_rect_make(r.x, 182, r.w, 14), foot, &gfx_font_6x12, C_DIM, 1,
                GFX_ALIGN_CENTER);
    if (m->rail_asked) {
        /* The card covers the overview's RAIL OFF: it stays at hand. */
        draw_button(c, nss_ask_rail_rect(), nss_text(NSS_T_RAIL_OFF, L), BTN_OFF, 0u);
    }
}

/* --------------------------------------------------------------- RUN page */

/**
 * @brief The RUN page's hash.
 * @param m The model.
 * @return The hash.
 */
static uint32_t run_sum(const nss_model_t *m)
{
    uint32_t h = 2166136261u;
    h = fnv(h, &m->lang, 1u);
    h = fnv(h, &m->run_port, 1u);
    h = fnv(h, &m->run_next, sizeof m->run_next);
    h = fnv(h, m->run_addr, sizeof m->run_addr);
    h = fnv(h, &m->run_out, 1u);
    h = fnv(h, &m->rail_mv_ok, sizeof m->rail_mv_ok);
    h = fnv(h, &m->rail_mv, sizeof m->rail_mv);
    return fnv_s(h, m->who);
}

/**
 * @brief Draw the RUN page under the band: the port a paired panel runs, that
 *        panel, what has power (nss_run_out_t), and STOP.
 * @param c The canvas.  @param m The model.
 */
static void draw_run(gfx_canvas_t *c, const nss_model_t *m)
{
    const uint8_t L = m->lang;
    const gfx_rect_t r = gfx_rect_make(NSS_GX, NSS_GY, NSS_GW, NSS_H - NSS_GY - NSS_FOOT);
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, 6, C_CARD);
    gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, 6, C_RED);
    char t[48];
    (void)snprintf(t, sizeof t, nss_text(m->run_next ? NSS_T_NEXT : NSS_T_RUNS, L), (unsigned)m->run_port);
    gfx_text_in(c, gfx_rect_make(r.x, r.y + 10, r.w, 20), t, &gfx_font_8x16, C_TEXT, 1,
                GFX_ALIGN_CENTER);
    if (m->who[0] != '\0') {
        (void)snprintf(t, sizeof t, "%s", m->who);
    } else {
        const uint8_t *a = m->run_addr;
        (void)snprintf(t, sizeof t, "%02X:%02X:%02X:%02X:%02X:%02X", a[5], a[4], a[3], a[2],
                       a[1], a[0]);
    }
    gfx_text_in(c, gfx_rect_make(r.x, r.y + 34, r.w, 20), t, &gfx_font_8x16, C_GREEN, 1,
                GFX_ALIGN_CENTER);
    static const uint8_t k_out[] = { NSS_T_OUT_OFF, NSS_T_R_STARTING, NSS_T_R_ON,
                                     NSS_T_OUT_ON, NSS_T_OUT_ALL };
    const uint8_t out = m->run_out <= (uint8_t)NSS_OUT_ALL ? m->run_out : 0u;
    char v[12] = "";
    if (out >= (uint8_t)NSS_OUT_RAIL && m->rail_mv_ok) {
        v[0] = ' ';
        (void)nss_fmt_v(m->rail_mv, v + 1, sizeof v - 1u);
    }
    (void)snprintf(t, sizeof t, "%s%s", nss_text(k_out[out], L), v);
    /* On is red with the bolt, a start under way amber. */
    const bool on = out >= (uint8_t)NSS_OUT_RAIL;
    gfx_text_in(c, gfx_rect_make(r.x, r.y + 60, r.w, 20), t, &gfx_font_8x16,
                on ? C_RED : out != (uint8_t)NSS_OUT_OFF ? C_AMBER : C_DIM, 1,
                GFX_ALIGN_CENTER);
    if (on) {
        bolt(c, r.x + (r.w - gfx_text_width(&gfx_font_8x16, t, 1)) / 2 - BOLT_W, r.y + 70);
    }
    draw_button(c, nss_ask_hold_rect(), nss_text(NSS_T_STOP, L), BTN_OFF, 0u);
}

/* ------------------------------------------------------------------ render */

int nss_render(nss_view_t *v, gfx_canvas_t *c, const nss_model_t *m,
               const nss_trace_t *t)
{
    const bool run = !m->ask && m->run_port != 0u;
    const uint8_t page = m->ask || run ? (uint8_t)NSS_PG_MAIN : m->ui.page;
    const nss_chan_t *ch = m->ask || run || page != NSS_PG_MAIN ? NULL : viewed(m);
    /* -2: the ARM card, -20: the RUN page, which cover every page; -3 - page: a page over
     * the overview (MENU, BOND, NODE INFO, LANGUAGE, BRIGHTNESS). */
    const int8_t view = m->ask ? (int8_t)-2 : run ? (int8_t)-20 : page != NSS_PG_MAIN ? (int8_t)(-3 - (int)page)
                        : ch != NULL ? m->view : (int8_t)-1;
    const bool whole = !v->drawn || view != v->view || (view == -1 && m->n != v->n);
    if (whole) {
        gfx_fill_rect(c, 0, 0, NSS_W, NSS_H, C_BG);
    }
    int parts = 0;
    if (page == NSS_PG_SPLASH && !m->ask) {
        /* The splash fills the screen: no band; the bar is drawn alone. */
        const uint32_t s = nsp_sum(m);
        if (whole || s != v->tiles) {
            nsp_draw(c, m);
            v->tiles = s;
            v->graph = (uint32_t)m->ui.splash_w;
            ++parts;
        } else if (v->graph != (uint32_t)m->ui.splash_w) {
            nsp_draw_bar(c, m);
            v->graph = (uint32_t)m->ui.splash_w;
            ++parts;
        }
        v->drawn = true;
        v->view = view;
        v->n = m->n;
        return parts;
    }
    const uint32_t b = band_sum(m);
    if (whole || b != v->band) {
        draw_band(c, m);
        v->band = b;
        ++parts;
    }
    if (m->ask) {
        const uint32_t s = ask_sum(m);
        if (whole || s != v->tiles) {
            draw_ask(c, m);
            v->tiles = s;
            ++parts;
        }
    } else if (run) {
        const uint32_t s = run_sum(m);
        if (whole || s != v->tiles) {
            draw_run(c, m);
            v->tiles = s;
            ++parts;
        }
    } else if (page == NSS_PG_BOND) {
        const uint32_t s = nbs_sum(m);
        if (whole || s != v->tiles) {
            nbs_draw(c, m);
            v->tiles = s;
            ++parts;
        }
    } else if (page != NSS_PG_MAIN) {
        const uint32_t s = nsm_sum(m);
        if (whole || s != v->tiles) {
            nsm_draw(c, m);
            v->tiles = s;
            ++parts;
        }
    } else if (ch != NULL) {
        int look;
        uint32_t s = fnv_s(tiles_sum(m) ^ (uint32_t)view, rail_button(m, &look));
        s = fnv(s, &m->rail, sizeof m->rail);   /* a port's ON is red with it */
        s = fnv(s, &look, sizeof look);
        s = fnv(s, &m->on_ok, sizeof m->on_ok);
        const uint16_t pm[2] = { button_pm(m, NSS_HOLD_RAIL), button_pm(m, NSS_HOLD_PORT) };
        s = fnv(s, pm, sizeof pm);
        s = fnv(s, &m->ui.back_down, sizeof m->ui.back_down);
        if (whole || s != v->tiles) {
            draw_chan(c, m, ch);
            v->tiles = s;
            ++parts;
        }
    } else {
        const uint32_t g = graph_sum(m, t);
        if (whole || g != v->graph) {
            draw_graph(c, m, t);
            v->graph = g;
            ++parts;
        }
        const uint32_t s = tiles_sum(m);
        if (whole || s != v->tiles) {
            draw_tiles(c, m);
            v->tiles = s;
            ++parts;
        }
    }
    v->drawn = true;
    v->view = view;
    v->n = m->n;
    return parts;
}
