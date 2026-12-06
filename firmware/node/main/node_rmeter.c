/**
 * @file node_rmeter.c
 * @brief The POWER role's reading faces of the round node (node_rface.h):
 *        METER's six cells and three rings, EXTREMES' six cells.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_rface.h"

#include <stdio.h>
#include <string.h>

#include "dial_text.h"
#include "ui_theme.h"

/** @brief µC in 1mAh and mJ in 1Wh. @{ */
#define UC_PER_MAH 3600000LL
#define MJ_PER_WH  3600000LL /**< mJ in 1Wh */
/** @} */

/** @brief The faces' words. */
typedef enum {
    TX_USED = 0,   /**< "USED": the run's charge */
    TX_ENERGY,     /**< "ENERGY": the run's energy */
    TX_TEMP,       /**< "TEMP": the hottest TMP1075 */
    TX_EDGE_EXT,   /**< METER's hint */
    TX_EDGE_VAL,   /**< EXTREMES' second hint */
    TX_RESET,      /**< EXTREMES' hint */
    TX_NO_SENSOR,  /**< METER without a window */
    TX_COUNT
} tx_t;

/** @brief The words, English then German, in tx_t order. */
static const char *const k_text[TX_COUNT][2] = {
    { "USED",                "VERBR." },
    { "ENERGY",              "ENERGIE" },
    { "TEMP",                "TEMP" },
    { "EDGE: MAX / MIN",     "RAND: MAX / MIN" },
    { "EDGE: VALUES",        "RAND: WERTE" },
    { "PRESS: RESET ALL",    "DRÜCKEN: ZURÜCKSETZEN" },
    { "NO SENSOR",           "KEIN SENSOR" },
};

/** @brief A word.  @param lang RCNODE_LANG_* @param t tx_t
 *  @return the text */
static const char *tx(uint8_t lang, tx_t t)
{
    return k_text[t][lang == RCNODE_LANG_DE ? 1 : 0];
}

/** @brief The language as the dial texts take it.  @param lang
 *  RCNODE_LANG_* @return DK_LANG_* */
static uint8_t dk(uint8_t lang)
{
    return lang == RCNODE_LANG_DE ? DK_LANG_DE : DK_LANG_EN;
}

/** @brief Set the two hints, the second in TEXT_FAINT.  @param s the
 *  scene @param a the first @param b the second @param color
 *  ui_color_id_t of the first */
static void hints(dial_scene_t *s, const char *a, const char *b,
                  uint8_t color)
{
    const char *t[2] = { a, b };
    for (int i = 0; i < 2; ++i) {
        dial_block_t *h = &s->hint[i];
        dk_text_copy(h->text, sizeof h->text, t[i]);
        h->y = (int16_t)(i == 0 ? 183 : 197);
        h->font = DIAL_FONT_FINE;
        h->color = i == 0 ? color : UI_C_TEXT_FAINT;
        h->lines = 1u;
        h->kind = DIAL_B_TEXT;
    }
}

/** @brief An arc's end for a share, 0 at or below 0.  @param num the part
 *  @param den the whole @return the end angle */
static uint32_t end_of(int64_t num, int64_t den)
{
    if (num <= 0 || den <= 0) {
        return 0u;
    }
    return gfx_ring_end((uint64_t)num, (uint64_t)den);
}

/**
 * @brief Set a cell.
 * @param s     the scene
 * @param i     the cell
 * @param label its label
 * @param value its value, NULL for "--"
 * @param unit  its unit
 * @param color ui_color_id_t
 */
static void cell(dial_scene_t *s, int i, const char *label,
                 const char *value, const char *unit, uint8_t color)
{
    dial_cell_t *c = &s->cell[i];
    dk_text_copy(c->label, sizeof c->label, label);
    dk_text_copy(c->value, sizeof c->value, value != NULL ? value : "--");
    dk_text_copy(c->unit, sizeof c->unit, value != NULL ? unit : "");
    c->color = color;
    c->used = true;
}

/** @brief A signed count in tenths as text: one decimal under 100, whole
 *  from 100, rounded half away from zero, clamped to ±99,999.
 *  @param t10 tenths @param buf the text @param n its size */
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

void nrf_meter(dial_scene_t *s, const nrf_live_t *l)
{
    static const uint8_t col[NV_Q_N] = { UI_C_VOLT, UI_C_CURR, UI_C_POWER };
    static const dial_text_id_t lab[NV_Q_N] = { DIAL_L_VOLT, DIAL_L_CURR,
                                                DIAL_L_PWR };
    char b[16];
    const uint8_t lang = dk(l->lang);
    s->face = DIAL_FACE_READING;
    for (int q = 0; q < NV_Q_N; ++q) {
        const bool ok = l->f.ok && nv_fmt(q, l->f.val[q], b, sizeof b) > 0u;
        cell(s, q, dial_text(lang, lab[q]), ok ? b : NULL, nv_unit(q),
             col[q]);
    }
    const int64_t mah = l->q_uc / UC_PER_MAH;
    snprintf(b, sizeof b, "%ld", (long)(mah < -99999 ? -99999
                                        : mah > 99999 ? 99999 : mah));
    cell(s, 3, tx(l->lang, TX_USED), l->acc ? b : NULL, "mAh", UI_C_TEAL);
    tenths(to_tenths(l->e_mj, MJ_PER_WH), b, sizeof b);
    cell(s, 4, tx(l->lang, TX_ENERGY), l->acc ? b : NULL, "Wh", UI_C_ACCENT);
    tenths(to_tenths(l->temp_mdeg, 1000), b, sizeof b);
    cell(s, 5, tx(l->lang, TX_TEMP), l->temp_ok ? b : NULL, "\xC2\xB0" "C",
         UI_C_LILAC);
    const int64_t vfs = (int64_t)l->v_ref_mv * 5 / 4;
    const int64_t wfs = (int64_t)l->fs_ma * vfs / 1000;
    dial_scene_signed_ring(s, 0, l->f.ok ? l->f.val[NV_Q_A] : 0,
                           l->fs_ma, UI_C_CURR);
    for (int i = 1; i < 3; ++i) {
        const int32_t v = l->f.ok ? l->f.val[i == 1 ? NV_Q_V : NV_Q_W] : 0;
        s->ring[i].used = true;
        s->ring[i].color = col[i == 1 ? NV_Q_V : NV_Q_W];
        s->ring[i].end = end_of(v < 0 ? -(int64_t)v : v, i == 1 ? vfs : wfs);
    }
    if (l->f.ok) {
        hints(s, tx(l->lang, TX_EDGE_EXT), "", UI_C_TEXT_FAINT);
    } else {
        hints(s, tx(l->lang, TX_NO_SENSOR), tx(l->lang, TX_EDGE_EXT),
              UI_C_WARN);
    }
}

void nrf_extremes(dial_scene_t *s, const nrf_live_t *l)
{
    static const uint8_t col[NV_Q_N] = { UI_C_VOLT, UI_C_CURR, UI_C_POWER };
    static const dial_text_id_t lab[NV_Q_N] = { DIAL_L_VOLT, DIAL_L_CURR,
                                                DIAL_L_PWR };
    s->face = DIAL_FACE_READING;
    for (int q = 0; q < NV_Q_N; ++q) {
        const nv_ext_t *e = &l->f.ext[q];
        for (int k = 0; k < 2; ++k) {
            char label[24];
            char b[16];
            snprintf(label, sizeof label, "%s %s",
                     dial_text(dk(l->lang), lab[q]), k == 0 ? "MAX" : "MIN");
            const bool ok = e->have
                            && nv_fmt(q, k == 0 ? e->hi : e->lo, b,
                                      sizeof b) > 0u;
            cell(s, 2 * q + k, label, ok ? b : NULL, nv_unit(q), col[q]);
        }
    }
    hints(s, tx(l->lang, TX_RESET), tx(l->lang, TX_EDGE_VAL),
          UI_C_TEXT_FAINT);
}
