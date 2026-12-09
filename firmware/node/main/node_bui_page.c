/**
 * @file node_bui_page.c
 * @brief The bench-style pages (node_bui.h): the boot screen, the POWER
 *        home, MAX/MIN, SETUP's hub, a category's list, a popup list,
 *        I2C SCAN, UNSAVED CHANGES, and the power and update popups.  The
 *        ANGLE home and CALIBRATE are node_bui_ang.c's, the keypad and
 *        the keyboard node_bui_keys.c's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_bui_int.h"

#include <stdio.h>
#include <string.h>

#include "node_setup.h"
#include "ui_theme.h"

/** @brief µC in 1mAh and mJ in 1Wh. @{ */
#define UC_PER_MAH 3600000LL
#define MJ_PER_WH  3600000LL /**< mJ in 1Wh */
/** @} */
/** @brief A reading card's height and the gap under it, px. @{ */
#define CARD_H   50
#define CARD_GAP 3 /**< under it */
#define CARD_H_C6 48 /**< the C6-1.47 upright's: the line under the three
                          clears the strip */
/** @} */
/** @brief A text line's height, px: 8x16. */
#define LINE_H 16
/** @brief The C6-1.47 upright's SWITCH OFF?: KEEP ON's top, px. */
#define PORT_ASK_Y 96
/** @brief A boot row's line on the C6-1.47, px. */
#define BOOT_ROW_H 14
/** @brief A popup's rim, px. */
#define RIM_W 4

/** @brief The band with the node's state.  @param p the page @param l the
 *  readings @param title the tag's text @param back the tag goes back */
static void band(nui_page_t *p, const nb_live_t *l, const char *title,
                 bool back)
{
    const char *word;
    nui_state_t st;
    nb_state_of(l, &word, &st);
    nui_band(p, title, back ? nb_tx(l->lang, DIAL_N_BACK) : NULL, NB_A_BACK,
             &st);
}

/**
 * @brief A count in tenths as text: one decimal under 100, whole from 100.
 * @param t10 tenths
 * @param buf receives it
 * @param n   its size
 */
static void tenths(int64_t t10, char *buf, size_t n)
{
    const int64_t a = t10 < 0 ? -t10 : t10;
    const char *sign = t10 < 0 ? "-" : "";
    if (a < 1000) {
        snprintf(buf, n, "%s%d.%d", sign, (int)(a / 10), (int)(a % 10));
    } else {
        const int64_t w = (a + 5) / 10;
        snprintf(buf, n, "%s%ld", sign, (long)(w > 99999 ? 99999 : w));
    }
}

/** @brief A ratio in tenths, rounded half away from zero.  @param v the
 *  value @param per its units in one @return tenths */
static int64_t to_tenths(int64_t v, int64_t per)
{
    const int64_t a = v < 0 ? -v : v;
    const int64_t t = (a * 10 + per / 2) / per;
    return v < 0 ? -t : t;
}

/** @brief A share in permille, 0 to 1000.  @param num the part
 *  @param den the whole @return permille; 0 without a whole */
static int16_t permille(int64_t num, int64_t den)
{
    if (den <= 0) {
        return 0;
    }
    const int64_t a = num < 0 ? -num : num;
    const int64_t v = a * 1000 / den;
    return (int16_t)(v > 1000 ? 1000 : v);
}

/** @brief The notice's line, when one stands.  @param s the state
 *  @param lang RCNODE_LANG_* @param ink receives its colour @return the
 *  text; NULL none */
static const char *note_text(const nb_t *s, uint8_t lang, uint8_t *ink)
{
    switch (s->note) {
    case NB_N_SETUP_PANEL:
        *ink = UI_C_WARN;
        return nb_tx(lang, DIAL_N_SETUP_PANEL);
    case NB_N_SAVED:
        *ink = UI_C_OK;
        return nb_tx(lang, DIAL_N_SAVED);
    default:
        return NULL;
    }
}

/**
 * @brief The SAVE button: SAVE in green while something differs, SAVED dim
 *        otherwise.
 * @param s    the state
 * @param lang RCNODE_LANG_*
 * @param b    receives it
 */
static void save_btn(const nb_t *s, uint8_t lang, nui_btn_t *b)
{
    const bool dirty = nb_dirty(s);
    b->label = dirty ? ns_text(lang, NS_TX_SAVE) : nb_tx(lang, DIAL_N_SAVED);
    b->act = NB_A_SAVE;
    b->fill = dirty ? (uint8_t)UI_C_OK : 0u;
    b->flags = dirty ? 0u : NUI_F_OFF;
}

/** @brief The boot screen.  @param s the state @param l the readings
 *  @param now the clock @param p the page */
static void page_boot(const nb_t *s, const nb_live_t *l, uint32_t now,
                      nui_page_t *p)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    const bool port = p->geo == NUI_GEO_PORT;
    const bool land = p->geo == NUI_GEO_LAND;
    const char *mark = "rcbench";
    int sx0 = 0;
    int sx1 = 0;
    (void)nui_span(f, f->tag_y, f->tag_y + f->tag_h + 4, &sx0, &sx1);
    const int room = f->tag_w > 0 ? f->tag_w : sx1 - sx0;
    const int mh = f->back_strip ? f->tag_h + 4 : f->tap;
    const uint8_t mf = nui_fit(mark, room - 16, mh - 4, NUI_FONT_20);
    const int mw = gfx_text_width(nui_font(mf), mark, 1) + 24;
    nui_item_t *it = nui_add(p, NUI_K_MARK,
                             gfx_rect_make((f->w - mw) / 2, f->tag_y, mw, mh),
                             0u);
    nui_copy(it->text, sizeof it->text, mark);
    it->font = mf;
    char ver[NUI_TXT];
    snprintf(ver, sizeof ver, "%s", l->version != NULL ? l->version : "");
    const char *rows[4][2] = {
        { nb_tx(lang, DIAL_N_BOARD), l->board != NULL ? l->board : "" },
        { nb_tx(lang, DIAL_N_ROLE), nb_role_word(lang, s->role) },
        { "BLE", l->ble_name != NULL ? l->ble_name : "" },
        { nb_tx(lang, DIAL_N_FIRMWARE), ver },
    };
    /* The C6-1.47 upright: each value under its label; turned: one row
     * each, 16px apart, under the mark. */
    const int y0 = land ? f->tag_y + mh + 2 : f->state_y + 6;
    const int pitch = port ? 2 * BOOT_ROW_H + 4 : land ? BOOT_ROW_H : 20;
    for (int i = 0; i < 4; ++i) {
        const int y = y0 + i * pitch;
        int x0 = 0;
        int x1 = 0;
        if (!nui_span(f, y, y + (port ? 2 * BOOT_ROW_H : LINE_H), &x0, &x1)) {
            continue;
        }
        x0 += port ? 6 : 12;
        x1 -= port ? 6 : 12;
        const int lw = port ? x1 - x0 : (x1 - x0) * 2 / 5;
        const int h = land || port ? BOOT_ROW_H : LINE_H;
        it = nui_add(p, NUI_K_TEXT, gfx_rect_make(x0, y, lw, h), 0u);
        nui_copy(it->text, sizeof it->text, rows[i][0]);
        it->ink = UI_C_TEXT_DIM;
        it->flags = NUI_F_LEFT;
        it = port ? nui_add(p, NUI_K_TEXT,
                            gfx_rect_make(x0, y + BOOT_ROW_H, x1 - x0, h), 0u)
                  : nui_add(p, NUI_K_TEXT,
                            gfx_rect_make(x0 + lw, y, x1 - x0 - lw, h), 0u);
        nui_copy(it->text, sizeof it->text, rows[i][1]);
        it->ink = i == 2 ? UI_C_ACCENT : UI_C_TEXT;
        it->flags = NUI_F_LEFT;
    }
    const int bar_y = land ? y0 + 4 * pitch + 1
                      : port ? y0 + 4 * pitch + 2 : y0 + 4 * pitch + 8;
    uint8_t ink = UI_C_WARN;
    const char *note = note_text(s, lang, &ink);
    const uint32_t gone = now - s->t_start;
    if (s->scr == NB_BOOT && gone < NB_BOOT_MS && !l->linked
        && (s->role == RCNODE_ROLE_POWER || s->role == RCNODE_ROLE_ANGLE)
        && !(land && note != NULL)) {
        /* The time left in steps of 100ms: the bar moves 10 times a
         * second, not at every draw. */
        const uint32_t left = (NB_BOOT_MS - gone + 99u) / 100u * 100u;
        int x0 = 0;
        int x1 = 0;
        if (nui_span(f, bar_y, bar_y + 6, &x0, &x1)) {
            const int in = land ? 60 : port ? 16 : 40;
            it = nui_add(p, NUI_K_BAR,
                         gfx_rect_make(x0 + in, bar_y, x1 - x0 - 2 * in, 6),
                         0u);
            it->v = permille(left, NB_BOOT_MS);
            it->ink = UI_C_ACCENT;
        }
    }
    if (land) {
        /* No row under the bar: the maker beside the mark, a notice in
         * the bar's place. */
        int x0 = 0;
        int x1 = 0;
        if (nui_span(f, f->tag_y, f->tag_y + mh, &x0, &x1)) {
            it = nui_add(p, NUI_K_TEXT,
                         gfx_rect_make((f->w + mw) / 2 + 4, f->tag_y,
                                       x1 - 4 - (f->w + mw) / 2 - 4, mh), 0u);
            nui_copy(it->text, sizeof it->text, "JuWi made");
            it->font = NUI_FONT_6;
            it->ink = UI_C_TEXT_FAINT;
            it->flags = NUI_F_RIGHT;
        }
        if (note != NULL) {
            nui_line(p, bar_y - 4, 14, note, NUI_FONT_6, ink);
        }
    } else {
        nui_line(p, f->body_y2 - 2 * LINE_H - 6, LINE_H, "JuWi made",
                 NUI_FONT_6, UI_C_TEXT_FAINT);
        if (note != NULL) {
            nui_line(p, f->body_y2 - LINE_H, LINE_H, note, NUI_FONT_8, ink);
        }
    }
    nui_btn_t b = { ns_text(lang, NS_TX_SETUP), NB_A_SETUP, 0u,
                    l->linked ? NUI_F_OFF : 0u };
    nui_strip(p, &b, 1u);
}

/** @brief The POWER home: VOLT, CURR and PWR as the panel's reading cards,
 *  the run's totals, MAX/MIN and SETUP.  @param s the state @param l the
 *  readings @param p the page */
static void page_power(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    static const uint8_t k_ink[NV_Q_N] = { UI_C_VOLT, UI_C_CURR, UI_C_POWER };
    static const dial_text_id_t k_lab[NV_Q_N] = { DIAL_L_VOLT, DIAL_L_CURR,
                                                  DIAL_L_PWR };
    const nui_frame_t *f = nui_frame(p->geo);
    const int card_h = p->geo == NUI_GEO_PORT ? CARD_H_C6 : CARD_H;
    const uint8_t lang = l->lang;
    char t[NUI_TXT];
    nb_title(s, l, t, sizeof t);
    band(p, l, t, false);
    const int64_t vfs = (int64_t)l->v_ref_mv * 5 / 4;
    const int64_t full[NV_Q_N] = { vfs, l->fs_ma,
                                   (int64_t)l->fs_ma * vfs / 1000 };
    for (int q = 0; q < NV_Q_N; ++q) {
        const int y = f->body_y + q * (card_h + CARD_GAP);
        int x0 = 0;
        int x1 = 0;
        if (!nui_span(f, y, y + card_h, &x0, &x1)) {
            continue;
        }
        nui_item_t *it = nui_add(p, NUI_K_HERO,
                                 gfx_rect_make(x0 + 2, y, x1 - x0 - 4,
                                               card_h), 0u);
        nui_copy(it->text, sizeof it->text, nb_tx(lang, k_lab[q]));
        it->ink = k_ink[q];
        it->font = NUI_FONT_N32;
        it->sfont = NUI_FONT_10;
        const bool ok = l->f.ok && nv_fmt(q, l->f.val[q], it->val,
                                          sizeof it->val) > 0u;
        if (!ok) {
            nui_copy(it->val, sizeof it->val, "--");
        }
        nui_copy(it->unit, sizeof it->unit, nv_unit(q));
        const nv_ext_t *e = &l->f.ext[q];
        char v[12];
        if (e->have && nv_fmt(q, q == NV_Q_V ? e->lo : e->hi, v, sizeof v)
                           > 0u) {
            /* The panel's card words: "min", and "pk" or German "max". */
            snprintf(it->sub, sizeof it->sub, "%s %s",
                     q == NV_Q_V ? "min"
                     : lang == RCNODE_LANG_DE ? "max" : "pk", v);
        }
        it->v2 = 1;
        it->v = ok ? permille(l->f.val[q], full[q]) : 0;
    }
    uint8_t ink = UI_C_TEXT_DIM;
    const char *note = note_text(s, lang, &ink);
    char line[NUI_TXT * 2];
    if (note == NULL && !l->f.ok) {
        note = nb_tx(lang, DIAL_N_NO_SENSOR);
        ink = UI_C_WARN;
    }
    if (note == NULL) {
        char mah[12] = "--";
        char wh[12] = "--";
        char tc[12] = "--";
        if (l->acc) {
            const int64_t m = l->q_uc / UC_PER_MAH;
            snprintf(mah, sizeof mah, "%ld", (long)(m < -99999 ? -99999
                                                    : m > 99999 ? 99999 : m));
            tenths(to_tenths(l->e_mj, MJ_PER_WH), wh, sizeof wh);
        }
        if (l->temp_ok) {
            tenths(to_tenths(l->temp_mdeg, 1000), tc, sizeof tc);
        }
        snprintf(line, sizeof line, "%smAh  %sWh  %s\xC2\xB0" "C", mah, wh,
                 tc);
        note = line;
        ink = UI_C_TEXT_DIM;
    }
    nui_line(p, f->body_y + 3 * (card_h + CARD_GAP), LINE_H, note,
             NUI_FONT_8, ink);
    const nui_btn_t b[2] = {
        { nb_tx(lang, DIAL_N_MAXMIN), NB_A_PEAKS, 0u, 0u },
        { ns_text(lang, NS_TX_SETUP), NB_A_SETUP, 0u,
          l->linked ? NUI_F_OFF : 0u },
    };
    nui_strip(p, b, 2u);
}

/** @brief MAX/MIN: the highest and lowest voltage, current and power, and
 *  RESET PEAKS.  @param l the readings @param p the page */
static void page_peaks(const nb_live_t *l, nui_page_t *p)
{
    static const uint8_t k_ink[NV_Q_N] = { UI_C_VOLT, UI_C_CURR, UI_C_POWER };
    static const dial_text_id_t k_lab[NV_Q_N] = { DIAL_L_VOLT, DIAL_L_CURR,
                                                  DIAL_L_PWR };
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    band(p, l, nb_tx(lang, DIAL_N_MAXMIN), true);
    const int rh = 34;
    const int y0 = f->body_y + 22;
    int x0 = 0;
    int x1 = 0;
    (void)nui_span(f, f->body_y, y0 + NV_Q_N * rh, &x0, &x1);
    x0 += 10;
    x1 -= 10;
    const int lw = (x1 - x0) * 3 / 10;
    const int cw = (x1 - x0 - lw) / 2;
    for (int k = 0; k < 2; ++k) {
        nui_item_t *it = nui_add(p, NUI_K_TEXT,
                                 gfx_rect_make(x0 + lw + k * cw, f->body_y,
                                               cw, 14), 0u);
        nui_copy(it->text, sizeof it->text, k == 0 ? "MAX" : "MIN");
        it->ink = UI_C_TEXT_DIM;
        it->font = NUI_FONT_6;
        it->flags = NUI_F_RIGHT;
    }
    for (int q = 0; q < NV_Q_N; ++q) {
        const int y = y0 + q * rh;
        nui_item_t *it = nui_add(p, NUI_K_TEXT,
                                 gfx_rect_make(x0, y, lw, rh - 4), 0u);
        nui_copy(it->text, sizeof it->text, nb_tx(lang, k_lab[q]));
        it->ink = k_ink[q];
        it->flags = NUI_F_LEFT;
        const nv_ext_t *e = &l->f.ext[q];
        for (int k = 0; k < 2; ++k) {
            char v[16] = "--";
            if (e->have) {
                (void)nv_fmt_unit(q, k == 0 ? e->hi : e->lo, v, sizeof v);
            }
            it = nui_add(p, NUI_K_TEXT,
                         gfx_rect_make(x0 + lw + k * cw, y, cw, rh - 4), 0u);
            nui_copy(it->text, sizeof it->text, v);
            it->font = NUI_FONT_10;
            it->flags = NUI_F_RIGHT;
        }
    }
    const nui_btn_t b = { nb_tx(lang, p->geo == NUI_GEO_ROUND ? DIAL_N_RESET_PEAKS
                                                 : DIAL_N_RESET_SHORT), NB_A_RESET, 0u,
                          0u };
    nui_strip(p, &b, 1u);
}

/** @brief SETUP's hub: the role's tiles and SAVE.  @param s the state
 *  @param l the readings @param p the page */
static void page_hub(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    band(p, l, ns_text(lang, NS_TX_SETUP), true);
    uint8_t tiles[NB_T_N];
    const unsigned n = nb_tiles(s, tiles);
    const unsigned cols = n > 1u ? 2u : 1u;
    const unsigned rows = (n + cols - 1u) / cols;
    const int th = (f->body_y2 - f->body_y - (int)(rows - 1u) * f->gap)
                   / (int)(rows > 1u ? rows : 2u);
    /* One width for every tile: the narrowest span of their rows. */
    int x0 = 0;
    int x1 = 0;
    (void)nui_span(f, f->body_y,
                   f->body_y + (int)rows * th + (int)(rows - 1u) * f->gap,
                   &x0, &x1);
    x0 += 1;
    x1 -= 1;
    for (unsigned r = 0u; r < rows; ++r) {
        const int y = f->body_y + (int)r * (th + f->gap);
        const int tw = (x1 - x0 - (int)(cols - 1u) * f->gap) / (int)cols;
        for (unsigned c = 0u; c < cols && r * cols + c < n; ++c) {
            const uint8_t t = tiles[r * cols + c];
            const char *name;
            const char *line;
            nb_tile_text(s, lang, t, &name, &line);
            nui_item_t *it = nui_add(p, NUI_K_TILE,
                                     gfx_rect_make(x0 + (int)c * (tw + f->gap),
                                                   y, tw, th),
                                     (uint16_t)(NB_A_TILE + t));
            nui_copy(it->text, sizeof it->text, name);
            /* The C6-1.47's tiles are 80px wide: the name alone, but
             * CALIBRATE's state. */
            if (p->geo == NUI_GEO_ROUND) {
                nui_copy(it->sub, sizeof it->sub, line);
            }
            it->font = f->font;
            if (t == NB_T_CAL) {
                naf_value(lang, 'c', l->ang.cal ? 1u : 0u, it->sub,
                          sizeof it->sub);
                it->ink = l->ang.cal ? UI_C_OK : UI_C_WARN;
            }
        }
    }
    nui_btn_t b;
    save_btn(s, lang, &b);
    nui_strip(p, &b, 1u);
}

/** @brief A category's list: a row per setting, SAVE.  @param s the state
 *  @param l the readings @param p the page */
static void page_list(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    const char *name;
    const char *line;
    nb_tile_text(s, lang, s->tile, &name, &line);
    band(p, l, name, true);
    uint8_t ids[NB_ROWS];
    char vals[NB_ROWS][NUI_TXT];
    nui_row_t rows[NB_ROWS];
    const unsigned n = nb_tile_rows(s, s->tile, ids);
    for (unsigned i = 0u; i < n; ++i) {
        nb_row_value(s, lang, ids[i], vals[i], sizeof vals[i]);
        rows[i] = (nui_row_t){ nb_row_name(lang, ids[i]), vals[i], 0u, 0u };
    }
    (void)nui_list(p, f->body_y, f->body_y2, rows, n, s->top, NB_A_ROW,
                   NUI_K_ROW);
    nui_btn_t b;
    save_btn(s, lang, &b);
    nui_strip(p, &b, 1u);
}

/** @brief A row's popup list: its choices, the one SETUP's copy holds in
 *  the accent, CANCEL.  @param s the state @param l the readings
 *  @param p the page */
static void page_pick(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    enum { MAX_OPTS = 18 };
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    band(p, l, nb_row_name(lang, s->row), true);
    char labels[MAX_OPTS][16];
    nui_row_t rows[MAX_OPTS];
    unsigned n = nb_opts(s, s->row);
    n = n > MAX_OPTS ? MAX_OPTS : n;
    const unsigned now_i = nb_opt_now(s, s->row);
    for (unsigned i = 0u; i < n; ++i) {
        rows[i] = (nui_row_t){
            nb_opt_label(s, lang, s->row, i, labels[i], sizeof labels[i]),
            NULL, 0u, i == now_i ? NUI_F_ON : 0u,
        };
    }
    (void)nui_list(p, f->body_y, f->body_y2, rows, n, s->ptop, NB_A_OPT,
                   NUI_K_OPT);
    const nui_btn_t b = { nb_tx(lang, DIAL_N_CANCEL), NB_A_CANCEL, 0u, 0u };
    nui_strip(p, &b, 1u);
}

/** @brief I2C SCAN: the answering addresses, AGAIN.  @param s the state
 *  @param l the readings @param p the page */
static void page_scan(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    enum { MAX_ROWS = 24 };
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    nui_band(p, ns_text(lang, NS_TX_SCAN), nb_tx(lang, DIAL_N_BACK),
             NB_A_BACK, NULL);
    char lines[MAX_ROWS][24];
    nui_row_t rows[MAX_ROWS];
    unsigned n = s->scan.n > MAX_ROWS ? MAX_ROWS : s->scan.n;
    char head[NUI_TXT];
    if (n > 0u) {
        snprintf(head, sizeof head, ns_text(lang, NS_TX_FOUND),
                 (unsigned)s->scan.n);
    } else {
        snprintf(head, sizeof head, "%s", ns_text(lang, NS_TX_NO_ANSWER));
    }
    nui_line(p, f->state_y, LINE_H, head, NUI_FONT_8, UI_C_TEXT_DIM);
    for (unsigned i = 0u; i < n; ++i) {
        nrf_scan_line(s->parts, s->n_parts, &s->scan,
                      nscan_at(&s->scan, i, false), lines[i],
                      sizeof lines[i]);
        rows[i] = (nui_row_t){ lines[i], NULL, 0u, 0u };
    }
    (void)nui_list(p, f->body_y, f->body_y2, rows, n, s->stop, 0u,
                   NUI_K_ROW);
    const nui_btn_t b = { ns_text(lang, NS_TX_AGAIN), NB_A_AGAIN, 0u, 0u };
    nui_strip(p, &b, 1u);
}

/** @brief A popup line's height: on the C6-1.47 upright two lines, so a
 *  long text wraps.  @param p the page @param h the round glass's
 *  @return px */
static int pop_h(const nui_page_t *p, int h)
{
    return p->geo == NUI_GEO_PORT ? 28 : h;
}

/** @brief UNSAVED CHANGES: what differs, STAY, DISCARD, SAVE.  @param s
 *  the state @param l the readings @param p the page */
static void page_leave(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    nui_item_t *it = nui_add(p, NUI_K_RIM, gfx_rect_make(0, 0, 0, 0), 0u);
    it->ink = UI_C_WARN;
    it->v = RIM_W;
    p->inset = RIM_W + 2;
    const bool port = p->geo == NUI_GEO_PORT;
    nui_line(p, f->tag_y + 14, pop_h(p, 24), nb_tx(lang, DIAL_N_UNSAVED),
             NUI_FONT_10, UI_C_WARN);
    uint8_t rows[NRF_ROW_N];
    unsigned n = nb_changed(s, rows);
    int y = f->tag_y + 46;
    const int lh = pop_h(p, LINE_H);
    /* The C6-1.47 upright holds 2 of the 3 buttons in a row: they stand
     * in the strip and the row above it. */
    const int by = port ? f->strip_y : f->body_y2 - f->tap;
    const int text_end = port ? by - f->pitch - 4 : f->body_y2 - f->tap - 4;
    if (s->role_edit != s->role) {
        char b[NUI_TXT * 2];
        snprintf(b, sizeof b, "%s: %s > %s", nb_tx(lang, DIAL_N_ROLE),
                 nb_role_word(lang, s->role), nb_role_word(lang,
                                                           s->role_edit));
        nui_line(p, y, lh, b, NUI_FONT_8, UI_C_TEXT);
        y += lh + 4;
    }
    for (unsigned i = 0u; i < n && y + lh <= text_end; ++i) {
        if (rows[i] == NRF_ROW_ROLE) {
            continue;
        }
        char was[NUI_TXT];
        char now[NUI_TXT];
        char b[NUI_TXT * 3];
        nb_row_saved(s, lang, rows[i], was, sizeof was);
        nb_row_value(s, lang, rows[i], now, sizeof now);
        snprintf(b, sizeof b, "%s: %s > %s", nb_row_name(lang, rows[i]), was,
                 now);
        nui_line(p, y, lh, b, NUI_FONT_8, UI_C_TEXT);
        y += lh + 4;
    }
    const nui_btn_t b[3] = {
        { nb_tx(lang, DIAL_N_STAY), NB_A_STAY, 0u, 0u },
        { nb_tx(lang, DIAL_N_DISCARD), NB_A_DISCARD, 0u, 0u },
        { ns_text(lang, NS_TX_SAVE), NB_A_SAVE, UI_C_OK, 0u },
    };
    nui_buttons(p, by, b, 3u);
}

void nb_page(const nb_t *s, const nb_live_t *l, uint32_t now_ms,
             nui_page_t *p)
{
    if (p == NULL) {
        return;
    }
    nui_page_init(p, s != NULL ? s->geo : NUI_GEO_ROUND);
    if (s == NULL || l == NULL) {
        return;
    }
    switch (s->scr) {
    case NB_HOME:
        if (s->role == RCNODE_ROLE_ANGLE) {
            nb_page_angle(s, l, now_ms, p);
        } else if (s->role == RCNODE_ROLE_POWER) {
            page_power(s, l, p);
        } else {
            page_boot(s, l, now_ms, p);
        }
        return;
    case NB_PEAKS:
        page_peaks(l, p);
        return;
    case NB_HUB:
        page_hub(s, l, p);
        return;
    case NB_LIST:
        page_list(s, l, p);
        return;
    case NB_PICK:
        page_pick(s, l, p);
        return;
    case NB_PAD:
    case NB_KEYS:
        nb_page_keys(s, l, p);
        return;
    case NB_SCAN:
        page_scan(s, l, p);
        return;
    case NB_CAL:
        nb_page_cal(s, l, p);
        return;
    case NB_LEAVE:
        page_leave(s, l, p);
        return;
    default:
        page_boot(s, l, now_ms, p);
        return;
    }
}

/** @brief A popup's rim and the node's title over it.  @param p the page
 *  @param ink ui_color_id_t of the rim @param title the node's title */
static void popup(nui_page_t *p, uint8_t ink, const char *title)
{
    const nui_frame_t *f = nui_frame(p->geo);
    nui_item_t *it = nui_add(p, NUI_K_RIM, gfx_rect_make(0, 0, 0, 0), 0u);
    it->ink = ink;
    it->v = RIM_W;
    p->inset = RIM_W + 8;
    if (title != NULL) {
        nui_line(p, f->tag_y + 8, 14, title, NUI_FONT_6, UI_C_TEXT_DIM);
    }
}

void nb_page_power(const nb_t *s, const nb_live_t *l,
                   const ncore_latch_out_t *o, uint32_t now_ms,
                   nui_page_t *p)
{
    if (p == NULL) {
        return;
    }
    nui_page_init(p, s != NULL ? s->geo : NUI_GEO_ROUND);
    if (s == NULL || l == NULL || o == NULL) {
        return;
    }
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    const int mid = f->h / 2;
    char t[NUI_TXT];
    nb_title(s, l, t, sizeof t);
    if (o->msg == NCORE_LM_WARN) {
        const bool lit = (now_ms / 500u) % 2u == 0u;
        popup(p, lit ? UI_C_DANGER : UI_C_EDGE, t);
        nui_line(p, mid - 50, 48, nb_tx(lang, DIAL_SWOFF_RELEASE),
                 NUI_FONT_12, lit ? UI_C_DANGER : UI_C_TEXT_DIM);
        nui_line(p, mid + 16, pop_h(p, LINE_H), nb_tx(lang, DIAL_SWOFF_HOLD_ON),
                 NUI_FONT_8, UI_C_TEXT_DIM);
        return;
    }
    if (o->msg == NCORE_LM_ASK) {
        char secs[NUI_TXT];
        popup(p, UI_C_WARN, t);
        /* Turned, the 172 rows hold the question, the seconds, the
         * buttons and the hint from the title down. */
        const bool land = p->geo == NUI_GEO_LAND;
        const int qy = land ? 28 : p->geo == NUI_GEO_PORT ? 40 : mid - 92;
        nui_line(p, qy, land ? 22 : 28, nb_tx(lang, DIAL_SWOFF_ASK),
                 land ? NUI_FONT_12 : NUI_FONT_16, UI_C_WARN);
        snprintf(secs, sizeof secs, nb_tx(lang, DIAL_UPD_SECS),
                 (unsigned)o->secs);
        nui_line(p, land ? 50 : p->geo == NUI_GEO_PORT ? 72 : mid - 58,
                 land ? 14 : LINE_H, secs,
                 land ? NUI_FONT_6 : NUI_FONT_8, UI_C_TEXT_DIM);
        const nui_btn_t b[2] = {
            { nb_tx(lang, DIAL_SWOFF_KEEP_ON), NB_A_KEEP, 0u,
              o->focus_off ? 0u : NUI_F_ON },
            { nb_tx(lang, DIAL_SWOFF_OFF), NB_A_OFF, UI_C_DANGER,
              o->focus_off ? NUI_F_ON : 0u },
        };
        if (p->geo == NUI_GEO_PORT) {
            /* 142px between the rims hold one 70px button a row: KEEP ON,
             * OFF under it, the hint under both. */
            nui_buttons(p, PORT_ASK_Y, &b[0], 1u);
            nui_buttons(p, PORT_ASK_Y + f->pitch, &b[1], 1u);
            nui_line(p, PORT_ASK_Y + f->pitch + f->tap + 6, 28,
                     nb_tx(lang, DIAL_N_KEY_SELECTS), NUI_FONT_6,
                     UI_C_TEXT_FAINT);
            return;
        }
        nui_buttons(p, land ? 66 : mid - 24, b, 2u);
        nui_line(p, land ? 138 : mid + 44, 14,
                 nb_tx(lang, DIAL_N_KEY_SELECTS), NUI_FONT_6, UI_C_TEXT_FAINT);
        return;
    }
    if (o->msg == NCORE_LM_EMPTY) {
        char v[16];
        popup(p, UI_C_DANGER, t);
        nui_line(p, p->geo == NUI_GEO_LAND ? mid - 54 : mid - 60, 28,
                 nb_tx(lang, DIAL_N_BATT_EMPTY), NUI_FONT_16,
                 UI_C_DANGER);
        snprintf(v, sizeof v, "%u.%02uV", (unsigned)(l->batt_mv / 1000u),
                 (unsigned)(l->batt_mv % 1000u / 10u));
        nui_line(p, mid - 24, 30, v, NUI_FONT_N24, UI_C_TEXT);
        nui_line(p, mid + 14, LINE_H, nb_tx(lang, DIAL_N_SWITCHING_OFF),
                 NUI_FONT_8, UI_C_TEXT_DIM);
        nui_line(p, mid + 40, 14, nb_tx(lang, DIAL_N_CHARGE_USB), NUI_FONT_6,
                 UI_C_TEXT_FAINT);
        return;
    }
    if (o->msg == NCORE_LM_ON_USB) {
        popup(p, UI_C_WARN, t);
        nui_line(p, mid - 50, 28, nb_tx(lang, DIAL_N_ON_USB), NUI_FONT_16,
                 UI_C_WARN);
        nui_line(p, mid - 10, pop_h(p, LINE_H), nb_tx(lang, DIAL_N_UNPLUG),
                 NUI_FONT_8, UI_C_TEXT);
        nui_line(p, mid + (p->geo == NUI_GEO_PORT ? 22 : 16), 14,
                 nb_tx(lang, DIAL_N_LINK_ENDED), NUI_FONT_6, UI_C_TEXT_DIM);
        return;
    }
    popup(p, UI_C_EDGE, t);
    nui_line(p, mid - 14, 28, nb_tx(lang, DIAL_N_SWITCHING_OFF), NUI_FONT_12,
             UI_C_TEXT_DIM);
}

void nb_page_update(uint8_t geo, uint8_t lang, const dial_face_view_t *v,
                    nui_page_t *p)
{
    if (p == NULL) {
        return;
    }
    nui_page_init(p, geo);
    if (v == NULL) {
        return;
    }
    const nui_frame_t *f = nui_frame(p->geo);
    const int mid = f->h / 2;
    char b[NUI_TXT * 2];
    popup(p, UI_C_ACCENT, NULL);
    nui_line(p, mid - 104, 28, nb_tx(lang, DIAL_UPD_TITLE), NUI_FONT_16,
             UI_C_ACCENT);
    snprintf(b, sizeof b, nb_tx(lang, DIAL_UPD_FROM_TO),
             (unsigned)v->upd_from[0], (unsigned)v->upd_from[1],
             (unsigned)v->upd_from[2], (unsigned)v->upd_to[0],
             (unsigned)v->upd_to[1], (unsigned)v->upd_to[2]);
    nui_line(p, mid - 68, LINE_H, b, NUI_FONT_8, UI_C_TEXT_DIM);
    if (v->upd == DIAL_UPD_ASK) {
        nui_line(p, mid - 40, 48, nb_tx(lang, DIAL_N_HOLD_BOOT), NUI_FONT_12,
                 UI_C_ACCENT);
        snprintf(b, sizeof b, nb_tx(lang, DIAL_UPD_SECS),
                 (unsigned)v->upd_secs);
        nui_line(p, mid + 16, LINE_H, b, NUI_FONT_8, UI_C_TEXT);
        nui_line(p, mid + 40, LINE_H, nb_tx(lang, DIAL_N_WAIT_REFUSED),
                 NUI_FONT_8, UI_C_WARN);
        return;
    }
    const unsigned pct = v->upd == DIAL_UPD_DONE ? 100u
                         : v->upd_pct > 100u ? 100u : v->upd_pct;
    snprintf(b, sizeof b, "%u%%", pct);
    nui_line(p, mid - 40, 30, b, NUI_FONT_12, UI_C_TEXT);
    int x0 = 0;
    int x1 = 0;
    if (nui_span(f, mid, mid + 8, &x0, &x1)) {
        nui_item_t *it = nui_add(p, NUI_K_BAR,
                                 gfx_rect_make(x0 + 40, mid, x1 - x0 - 80, 8),
                                 0u);
        it->v = (int16_t)(pct * 10u);
        it->ink = UI_C_ACCENT;
    }
    nui_line(p, mid + 24, LINE_H,
             nb_tx(lang, v->upd == DIAL_UPD_DONE ? DIAL_UPD_RESTART
                                                 : DIAL_N_KEEP_NODE_ON),
             NUI_FONT_8, UI_C_TEXT);
}
