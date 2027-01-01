/**
 * @file
 * @brief SERVO NODE's frame: the tabs, the rail strip, the footer, the
 *        source tags and the source list (srvn_int.h).
 *
 * The rail strip, left to right: the RAIL button (RAIL OFF on the press
 * while the rail is on or starting, HOLD 2s: RAIL ON else); the rail's
 * state (RAIL OFF, RAIL STARTING, RAIL ON 6.02V, RAIL FAULT with the
 * reason in the danger colour); then SET, VIN, TOTAL (the channels'
 * window means together), PORTS n/9, and the stream's packets a second
 * with the gaps counted on this link.  A fault replaces SET, TOTAL and
 * PORTS with its reason.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <stdio.h>
#include <string.h>

#include "ui_footer.h"
#include "ui_tabs.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"

void sn_text(gfx_canvas_t *c, gfx_rect_t r, const char *t,
             const gfx_font_t *f, gfx_color_t ink, gfx_align_t align)
{
    gfx_text_in(c, r, t, f, ink, 1, align);
}

void sn_draw_hold(gfx_canvas_t *c, srvn_part_t p, int k, const char *label,
                  ui_action_t next)
{
    static ui_hold_t idle;
    const bool mine = sn.press_hold && sn_pressed(p, k);
    const gfx_rect_t r = p == SRVN_P_T_RUN ? sn_card_key(p) : srvn_part_rect(p, k);
    ui_action_hold(c, r, label, UI_ACTION_AVAILABLE, next,
                   mine ? &sn.hold : &idle, mine, sn_why(p, k) == SRVN_WHY_OK,
                   UI_FONT_LABEL);
}

/**
 * @brief An OFF on the press, red.
 * @param c The canvas.  @param p The part.  @param k Its index.
 * @param label Its label.
 */
static void draw_off(gfx_canvas_t *c, srvn_part_t p, int k, const char *label)
{
    ui_button_font(c, srvn_part_rect(p, k), label,
                   ui_action_fill(UI_ACTION_ACTIVE), false, true, UI_FONT_LABEL);
}

void sn_draw_src(gfx_canvas_t *c, gfx_rect_t r, unsigned k, bool tappable)
{
    const uint8_t s = srvn_src(&sn.view, k);
    const char *t = s == RCNODE_SSRC_PASS    ? "PASS-THROUGH"
                    : s == RCNODE_SSRC_BENCH ? "BENCH"
                    : s == RCNODE_SSRC_OFF   ? TR(OFF) : "--";
    const gfx_color_t ink = s == RCNODE_SSRC_PASS    ? UI_ACCENT
                            : s == RCNODE_SSRC_BENCH ? UI_WARN : UI_TEXT_DIM;
    if (tappable) {
        ui_key_face(c, r, UI_PANEL_HI,
                    sn_pressed(SRVN_P_SRC, (int)k) ? UI_ACCENT : UI_EDGE);
    } else {
        ui_well(c, r, UI_PANEL);
    }
    sn_text(c, gfx_rect_make(r.x + 8, r.y, r.w - 12, r.h), t, UI_FONT_LABEL, ink,
            GFX_ALIGN_LEFT);
}

/** @brief The tabs.  @param c The canvas. */
static void draw_tabs(gfx_canvas_t *c)
{
    static const ui_text_id_t k_ids[SRVN_TABS] = {
        TX_SVN_TAB_CHANNELS, TX_SVN_TAB_PASS, TX_SVN_TAB_POWER,
        TX_SVN_TAB_GRAPH, TX_SVN_TAB_LOG, TX_SVN_TAB_TEST, TX_SNB_TAB,
    };
    ui_tabs_t t;
    ui_tabs_init_text(&t, k_ids, (int)SRVN_TABS,
                      gfx_rect_make(SN_TAB_X, SN_TAB_Y,
                                    (int)SRVN_TABS * SN_TAB_W
                                        + ((int)SRVN_TABS - 1) * SN_TAB_GAP,
                                    SN_TAB_H));
    t.selected = sn.chan >= 0 ? (int)SRVN_TAB_CHANNELS : (int)sn.tab;
    t.pressed = sn.have_press && sn.press == SRVN_P_TAB ? sn.press_k : -1;
    ui_tabs_render(&t, c);
}

/** @brief The gap after a field of the strip, px. */
#define FIELD_GAP 14
/** @brief The log's sign: its dot's radius and its room left of the text,
 *         px. @{ */
#define LOG_DOT_R  6
#define LOG_DOT_W 18 /**< the dot, and what stays free beside it */
/** @} */

/** @brief The fields behind the rail's word, left to right. */
typedef enum {
    F_FAULT = 0, /**< a tripped rail's reason, in place of the next three */
    F_SET,       /**< the set point */
    F_TOTAL,     /**< the channels' currents added */
    F_PORTS,     /**< the ports that are on */
    F_VIN,       /**< the supply */
    F_RATE,      /**< the stream's rate and gaps, or that there is none */
    F_COUNT      /**< the number of fields */
} strip_field_t;

/** @brief One field of the strip. */
typedef struct {
    char        text[40]; /**< the text; "" for none */
    gfx_color_t ink;      /**< its colour */
    bool        keep;     /**< a fault or a warning: never left out */
} field_t;

/**
 * @brief The strip's fields as the node reports them.
 * @param v The view, its state known.  @param r The rail's state.
 * @param f Receives F_COUNT fields.
 */
static void strip_fields(const srv_view_t *v, srvn_rail_t r, field_t *f)
{
    char t[16];
    memset(f, 0, F_COUNT * sizeof(*f));
    for (unsigned i = 0; i < F_COUNT; ++i) {
        f[i].ink = UI_TEXT_DIM;
    }
    if (r == SRVN_RAIL_FAULT) {
        (void)srvn_fault_text(v, f[F_FAULT].text, sizeof(f[F_FAULT].text));
        f[F_FAULT].ink = UI_DANGER;
        f[F_FAULT].keep = true;
    } else {
        const uint16_t set = srvn_set_mv(v);
        snprintf(f[F_SET].text, sizeof(f[F_SET].text), TR(SVN_SET),
                 set != 0u ? srvn_fmt_v(set, t, sizeof(t)) : "--");
        int32_t total = 0;
        for (unsigned k = 0; k < RCNODE_SRV_CH && srvn_win(v); ++k) {
            total += v->w.win.ch[k].mean_ma;
        }
        snprintf(f[F_TOTAL].text, sizeof(f[F_TOTAL].text), TR(SVN_TOTAL),
                 srvn_win(v) ? srvn_fmt_a(total, t, sizeof(t)) : "--");
        f[F_TOTAL].ink = UI_CURR;
        unsigned on = 0u;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            on += (v->f.port_on >> k) & 1u;
        }
        snprintf(f[F_PORTS].text, sizeof(f[F_PORTS].text), TR(SVN_PORTS), on);
        f[F_PORTS].keep = r == SRVN_RAIL_OFF && on != 0u;
    }
    snprintf(f[F_VIN].text, sizeof(f[F_VIN].text), "VIN %s",
             srvn_fmt_v(v->f.vin_mv, t, sizeof(t)));
    if (v->win_st == (uint8_t)SRV_WINS_ON) {
        snprintf(f[F_RATE].text, sizeof(f[F_RATE].text), TR(SVN_RATE),
                 (unsigned)v->w.per_s, (unsigned long)v->w.gaps);
        f[F_RATE].keep = !v->win_fresh;
    } else if (v->win_st == (uint8_t)SRV_WINS_NONE) {
        snprintf(f[F_RATE].text, sizeof(f[F_RATE].text), "%s",
                 TR(SVN_NO_STREAM_SHORT));
        f[F_RATE].keep = true;
    }
    f[F_PORTS].ink = f[F_PORTS].keep ? UI_WARN : UI_TEXT_DIM;
    f[F_RATE].ink = f[F_RATE].keep ? UI_WARN : UI_TEXT_DIM;
}

/** @brief A field's room, its gap included.  @param f The field.
 *  @return px; 0 for an empty one. */
static int field_w(const field_t *f)
{
    return f->text[0] != '\0'
               ? gfx_text_width(UI_FONT_LABEL, f->text, 1) + FIELD_GAP : 0;
}

/**
 * @brief Draw the fields from @p x: while they are wider than @p room, the
 *        last one that is no fault and no warning is left out.
 * @param c The canvas.  @param x The first one's left edge.
 * @param room The room, px.  @param f F_COUNT fields.
 */
static void draw_fields(gfx_canvas_t *c, int x, int room, field_t *f)
{
    int w = 0;
    for (unsigned i = 0; i < F_COUNT; ++i) {
        w += field_w(&f[i]);
    }
    for (unsigned i = F_COUNT; i-- > 0u && w > room;) {
        if (!f[i].keep) {
            w -= field_w(&f[i]);
            f[i].text[0] = '\0';
        }
    }
    for (unsigned i = 0; i < F_COUNT; ++i) {
        const int fw = field_w(&f[i]);
        if (fw != 0) {
            sn_text(c, gfx_rect_make(x, SN_STRIP_Y, fw - FIELD_GAP + 2, SN_STRIP_H),
                    f[i].text, UI_FONT_LABEL, f[i].ink, GFX_ALIGN_LEFT);
            x += fw;
        }
    }
}

/**
 * @brief The running log's sign at the strip's right end, on every tab: the
 *        red dot, the file's name and its time.
 * @param c The canvas.
 * @return The left edge of its room; the strip's right end without a log.
 */
static int draw_log_sign(gfx_canvas_t *c)
{
    if (!sn.log.on) {
        return SN_X1;
    }
    char t[40];
    gfx_color_t ink;
    (void)sn_log_state(t, sizeof(t), &ink);
    const int w = gfx_text_width(UI_FONT_LABEL, t, 1);
    const int x = SN_X1 - 12 - w;
    gfx_fill_circle(c, x - 10, SN_STRIP_Y + SN_STRIP_H / 2, LOG_DOT_R, UI_DANGER);
    sn_text(c, gfx_rect_make(x, SN_STRIP_Y, w + 2, SN_STRIP_H), t, UI_FONT_LABEL,
            UI_TEXT, GFX_ALIGN_LEFT);
    return x - LOG_DOT_W;
}

/** @brief The rail strip: the rail's word and voltage, the fields, and the
 *         running log's sign, whose room comes before the fields'.
 *  @param c The canvas. */
static void draw_strip(gfx_canvas_t *c)
{
    const srv_view_t *v = &sn.view;
    const int x0 = SN_X0 + SN_RAIL_W + 6;
    ui_well_edge(c, gfx_rect_make(x0, SN_STRIP_Y, SN_X1 - x0, SN_STRIP_H), UI_PANEL,
                 UI_EDGE);
    if (sn_is_off(SRVN_P_RAIL, 0)) {
        draw_off(c, SRVN_P_RAIL, 0, TR(SVN_RAIL_OFF));
    } else {
        sn_draw_hold(c, SRVN_P_RAIL, 0, TR(SVN_RAIL_ON_HOLD), UI_ACTION_ACTIVE);
    }
    const bool up = srvn_up(v);
    const srvn_rail_t r = srvn_rail(v);
    char a[48];
    const gfx_color_t ink = !up ? UI_TEXT_DIM
                            : r == SRVN_RAIL_ON       ? UI_DANGER
                            : r == SRVN_RAIL_STARTING ? UI_WARN
                            : r == SRVN_RAIL_FAULT    ? UI_DANGER : UI_TEXT_DIM;
    if (!up) {
        snprintf(a, sizeof(a), "%s", TR(SVN_ST_NONE));
    } else if (r == SRVN_RAIL_ON) {
        char b[16];
        snprintf(a, sizeof(a), TR(SVN_ST_ON), srvn_fmt_v(v->f.rail_mv, b, sizeof(b)));
    } else {
        snprintf(a, sizeof(a), "%s",
                 r == SRVN_RAIL_STARTING ? TR(SVN_ST_STARTING)
                 : r == SRVN_RAIL_FAULT  ? TR(SVN_ST_FAULT) : TR(SVN_ST_OFF));
    }
    const int wa = gfx_text_width(&gfx_font_10x20, a, 1);
    int x = x0 + 10;
    if (up && r == SRVN_RAIL_ON) {
        ui_bolt(c, x + 5, SN_STRIP_Y + SN_STRIP_H / 2, ink);
        x += UI_BOLT_W;
    }
    sn_text(c, gfx_rect_make(x, SN_STRIP_Y, wa + 2, SN_STRIP_H), a,
            &gfx_font_10x20, ink, GFX_ALIGN_LEFT);
    x += wa + 16;
    const int end = draw_log_sign(c);
    if (up) {
        field_t f[F_COUNT];
        strip_fields(v, r, f);
        draw_fields(c, x, end - x, f);
    }
}

/** @brief The footer: the name with the live line, ARM or DISARM, and the
 *         channel view's port.
 *  @param c The canvas. */
static void draw_footer(gfx_canvas_t *c)
{
    ui_footer_clear(c);
    char name[32], line[64];
    if (sn.chan >= 0) {
        snprintf(name, sizeof(name), TR(SVN_NAME_CHANNEL), (unsigned)sn.chan + 1u);
    } else {
        snprintf(name, sizeof(name), "%s",
                 sn.tab == SRVN_TAB_PASS    ? TR(SVN_NAME_PASS)
                 : sn.tab == SRVN_TAB_POWER ? TR(SVN_TAB_POWER)
                 : sn.tab == SRVN_TAB_GRAPH ? TR(SVN_TAB_GRAPH)
                 : sn.tab == SRVN_TAB_LOG   ? TR(SVN_TAB_LOG)
                 : sn.tab == SRVN_TAB_TEST  ? TR(SVN_TAB_TEST)
                 : sn.tab == SRVN_TAB_BUS   ? TR(SNB_TAB)
                                            : TR(SVN_TAB_CHANNELS));
    }
    gfx_color_t ink = UI_TEXT_DIM;
    (void)srvn_live_text(&sn.view, line, sizeof(line), &ink);
    const gfx_rect_t r = ui_footer_rect(UI_FOOTER_NAME);
    sn_text(c, gfx_rect_make(r.x + 16, r.y, r.w - 16, 26), name, &gfx_font_12x24,
            UI_TEXT, GFX_ALIGN_LEFT);
    const gfx_font_t *lf = gfx_text_width(&gfx_font_10x20, line, 1) <= r.w - 16
                               ? &gfx_font_10x20 : UI_FONT_LABEL;
    sn_text(c, gfx_rect_make(r.x + 16, r.y + 26, r.w - 16, 22), line, lf, ink,
            GFX_ALIGN_LEFT);
    if (srvn_asking(&sn.view)) {
        ui_button_font(c, srvn_part_rect(SRVN_P_ARM, 0), TR(SVN_ARM_ASK),
                       ui_action_fill(UI_ACTION_WAITING), false, true, UI_FONT_LABEL);
    } else if (sn_is_off(SRVN_P_ARM, 0)) {
        draw_off(c, SRVN_P_ARM, 0, TR(SVN_DISARM));
    } else {
        /* The node asks on its own screen first: amber, then DISARM. */
        sn_draw_hold(c, SRVN_P_ARM, 0, TR(SVN_ARM_HOLD), UI_ACTION_WAITING);
    }
    if (sn.chan < 0) {
        return;
    }
    if (sn_is_off(SRVN_P_CH_PORT, 0)) {
        /* One port of the group: an outline, as on the PORTS tab. */
        ui_button_outline(c, srvn_part_rect(SRVN_P_CH_PORT, 0), TR(SVN_PORT_OFF_BTN),
                          UI_DANGER, false, true, UI_FONT_LABEL);
    } else {
        sn_draw_hold(c, SRVN_P_CH_PORT, 0, TR(SVN_CV_PORT_ON), UI_ACTION_ACTIVE);
    }
}

void sn_draw_frame(gfx_canvas_t *c)
{
    draw_tabs(c);
    draw_strip(c);
    draw_footer(c);
}

void sn_draw_list(gfx_canvas_t *c)
{
    const unsigned k = (unsigned)sn.list;
    const gfx_rect_t box = gfx_rect_make(SN_LIST_X, SN_LIST_Y, SN_LIST_W,
                                         SN_LIST_HEAD + SRVN_LIST_ROWS * SN_LIST_RP + 4);
    ui_choice_list(c, box);
    char t[48];
    snprintf(t, sizeof(t), TR(SVN_LIST_TITLE), k + 1u);
    ui_panel_header(c, box, t, UI_ACCENT);
    const char *const rows[SRVN_LIST_ROWS - 1] = {
        TR(OFF), "PASS-THROUGH", "BENCH",
    };
    const uint8_t now = srvn_src(&sn.view, k);
    for (int i = 0; i < SRVN_LIST_ROWS; ++i) {
        ui_choice_row(c, srvn_part_rect(SRVN_P_LIST, i),
                      i < SRVN_LIST_ROWS - 1 ? rows[i] : TR(SVN_LIST_ALL),
                      i < SRVN_LIST_ROWS - 1 && now == (uint8_t)i,
                      sn_pressed(SRVN_P_LIST, i));
    }
}
