/**
 * @file node_bui_ang.c
 * @brief The ANGLE role's bench-style pages (node_bui.h): the home with the
 *        DEFLECTION and TRAILING EDGE cards, the hinge's state, ZERO and
 *        SETUP; CALIBRATE's step screens and its result.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_bui_int.h"

#include <stdio.h>
#include <string.h>

#include "node_setup.h"
#include "ui_theme.h"

/** @brief The cell under this is low: BATTERY LOW, mV. */
#define BATT_LOW_MV 3500u
/** @brief A cell reading under this is no cell: USB, mV. */
#define BATT_NONE_MV 1000u
/** @brief A text line's height and pitch, px. @{ */
#define LINE_H 16
#define LINE_P 18 /**< pitch */
/** @} */
/** @brief The cards' heights, px. @{ */
#define DEFL_H 66
#define EDGE_H 50 /**< TRAILING EDGE */
#define CARD_GAP 4 /**< under a card */
#define LAND_CARD_H 60 /**< landscape: both cards, side by side, no
                           line under the label */
#define C6_DEFL_H 70 /**< the C6-1.47 upright: DEFLECTION */
#define C6_EDGE_H 56 /**< and TRAILING EDGE */
/** @} */

/** @brief The hinge's state. */
typedef enum {
    HINGE_OK = 0,   /**< q 0.87g or more (hinge_of()) */
    HINGE_STEEP,    /**< q 0.50g to 0.87g */
    HINGE_TOO,      /**< q under 0.50g */
} hinge_t;

/** @brief How far q passes a threshold before the band changes, g. */
#define NB_HINGE_HYST 0.01f

/**
 * @brief The hinge's band of a reading, from the band on show: OK leaves
 *        under 0.86g and comes back from 0.88g; TOO STEEP comes under
 *        0.49g and leaves from 0.51g.
 * @param was the band on show, hinge_t
 * @param q   the axis's quality, g
 * @return hinge_t
 */
static uint8_t hinge_of(uint8_t was, float q)
{
    const float ok = was == HINGE_OK ? NAF_Q_OK - NB_HINGE_HYST
                                     : NAF_Q_OK + NB_HINGE_HYST;
    const float steep = was == HINGE_TOO ? NAF_Q_STEEP + NB_HINGE_HYST
                                         : NAF_Q_STEEP - NB_HINGE_HYST;
    return q >= ok ? HINGE_OK : q >= steep ? HINGE_STEEP : HINGE_TOO;
}

void nb_hinge(nb_t *s, const nb_live_t *l)
{
    if (s != NULL && l != NULL && l->ang.have) {
        s->hinge = hinge_of(s->hinge, l->ang.q);
    }
}

/** @brief A signed angle with one decimal: "+12.4", "-23.0", "0.0".
 *  @param deg the angle @param buf receives it @param n its size */
static void angle_text(float deg, char *buf, size_t n)
{
    const float r = deg < 0.0f ? deg - 0.05f : deg + 0.05f;
    int32_t t = (int32_t)(r * 10.0f);
    const char *sign = t > 0 ? "+" : t < 0 ? "-" : "";
    t = t < 0 ? -t : t;
    snprintf(buf, n, "%s%ld.%ld", sign, (long)(t / 10), (long)(t % 10));
}

/** @brief Tenths of a mm as a signed text: "+12.9".  @param mm10 0.1mm
 *  @param buf receives it @param n its size */
static void mm_text(int32_t mm10, char *buf, size_t n)
{
    const char *sign = mm10 > 0 ? "+" : mm10 < 0 ? "-" : "";
    const int32_t a = mm10 < 0 ? -mm10 : mm10;
    snprintf(buf, n, "%s%ld.%ld", sign, (long)(a / 10), (long)(a % 10));
}

/**
 * @brief The warm-up's line: "WARMING UP +0.4°C/min", the rate left out
 *        while the node has none.
 * @param lang RCNODE_LANG_*
 * @param a    the readings
 * @param buf  receives it
 * @param n    its size
 */
static void warm_line(uint8_t lang, const naf_live_t *a, char *buf, size_t n)
{
    if (!a->warm_rated) {
        nui_copy(buf, n, nb_tx(lang, DIAL_N_WARMING));
        return;
    }
    const int r = a->warm < 0 ? -(int)a->warm : (int)a->warm;
    char v[12];
    snprintf(v, sizeof v, "%s%d.%d", a->warm < 0 ? "-" : "+", r / 10,
             r % 10);
    snprintf(buf, n, nb_tx(lang, DIAL_N_WARMING_RATE), v);
}

/**
 * @brief The home's state lines: a notice, else WARMING UP, the hinge,
 *        the calibration, the cell and the LENGTH.
 * @param s     the state
 * @param l     the readings
 * @param lines receives up to 3 lines
 * @param inks  receives their ui_color_id_t
 * @return the lines' count
 */
static unsigned state_lines(const nb_t *s, const nb_live_t *l,
                            char lines[3][NUI_TXT], uint8_t inks[3])
{
    const uint8_t lang = l->lang;
    const naf_live_t *a = &l->ang;
    unsigned n = 0u;
    switch (s->note) {
    case NB_N_ZERO_SET:
        nui_copy(lines[0], NUI_TXT, nb_tx(lang, DIAL_N_ZERO_SET));
        nui_copy(lines[1], NUI_TXT, nb_tx(lang, DIAL_N_SCREEN_ONLY));
        nui_copy(lines[2], NUI_TXT, nb_tx(lang, DIAL_N_NOT_SAVED));
        inks[0] = UI_C_OK;
        inks[1] = inks[2] = UI_C_TEXT_DIM;
        return 3u;
    case NB_N_ZERO_PANEL:
        nui_copy(lines[0], NUI_TXT, nb_tx(lang, DIAL_N_ZERO_PANEL));
        inks[0] = UI_C_WARN;
        return 1u;
    case NB_N_ZERO_NONE:
        nui_copy(lines[0], NUI_TXT, nb_tx(lang, DIAL_N_NO_SENSOR));
        inks[0] = UI_C_WARN;
        return 1u;
    case NB_N_SETUP_PANEL:
        nui_copy(lines[0], NUI_TXT, nb_tx(lang, DIAL_N_SETUP_PANEL));
        inks[0] = UI_C_WARN;
        return 1u;
    case NB_N_ZERO_WARM:
        nui_copy(lines[0], NUI_TXT, nb_tx(lang, DIAL_N_ZERO_WARMING));
        warm_line(lang, a, lines[1], NUI_TXT);
        inks[0] = inks[1] = UI_C_WARN;
        return 2u;
    default:
        break;
    }
    if (a->remote_cal) {
        nui_copy(lines[n], NUI_TXT, nb_tx(lang, DIAL_N_REMOTE_CAL));
        inks[n++] = UI_C_ACCENT;
    }
    if (a->warming) {
        warm_line(lang, a, lines[n], NUI_TXT);
        inks[n++] = UI_C_WARN;
    }
    if (!a->have) {
        nui_copy(lines[n], NUI_TXT, nb_tx(lang, DIAL_N_NO_SENSOR));
        inks[n++] = UI_C_WARN;
    } else {
        const uint8_t h = hinge_of(s->hinge, a->q);
        if (h == HINGE_OK) {
            nui_copy(lines[n], NUI_TXT, nb_tx(lang, DIAL_N_HINGE_OK));
            inks[n++] = UI_C_OK;
        } else {
            snprintf(lines[n], NUI_TXT,
                     nb_tx(lang, h == HINGE_STEEP ? DIAL_N_HINGE_STEEP
                                                  : DIAL_N_HINGE_TOO_STEEP),
                     (double)a->q);
            inks[n++] = h == HINGE_STEEP ? UI_C_WARN : UI_C_DANGER;
        }
        if (h != HINGE_OK && (a->cal || h == HINGE_TOO) && n < 3u) {
            nui_copy(lines[n], NUI_TXT, nb_tx(lang, DIAL_N_HINGE_LEVEL));
            inks[n++] = h == HINGE_STEEP ? UI_C_WARN : UI_C_DANGER;
        }
    }
    if (!a->cal && n < 3u) {
        nui_copy(lines[n], NUI_TXT, nb_tx(lang, DIAL_N_UNCAL));
        inks[n++] = UI_C_WARN;
    }
    if (l->batt_mv >= BATT_NONE_MV && l->batt_mv < BATT_LOW_MV && n < 3u) {
        snprintf(lines[n], NUI_TXT, nb_tx(lang, DIAL_N_BATT_LOW),
                 (unsigned)(l->batt_mv / 1000u),
                 (unsigned)(l->batt_mv % 1000u / 10u));
        inks[n++] = UI_C_WARN;
    }
    if (a->len_mm < NAF_LEN_MIN && n < 3u) {
        nui_copy(lines[n], NUI_TXT, nb_tx(lang, DIAL_N_NO_LENGTH));
        inks[n++] = UI_C_WARN;
    }
    return n;
}

/**
 * @brief Where ZERO and SETUP hide: the round 1.85's TAP: BUTTONS, or the
 *        C6-1.47's HOLD 5s: BUTTONS over a bar of the hold so far.
 * @param s   the state
 * @param l   the readings
 * @param now the clock
 * @param p   the page
 */
static void btns_hint(const nb_t *s, const nb_live_t *l, uint32_t now,
                      nui_page_t *p)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const bool hold = p->geo != NUI_GEO_ROUND;
    const int y = f->strip_y + (f->tap - LINE_H) / 2;
    nui_line(p, hold ? y - 6 : y, LINE_H,
             nb_tx(l->lang, hold ? DIAL_N_HOLD_BUTTONS : DIAL_N_TAP_BUTTONS),
             NUI_FONT_8, UI_C_TEXT_FAINT);
    int x0 = 0;
    int x1 = 0;
    const uint16_t pm = nb_hold_pm(s, now);
    if (hold && pm > 0u && nui_span(f, y + 14, y + 20, &x0, &x1)) {
        nui_item_t *it = nui_add(p, NUI_K_BAR,
                                 gfx_rect_make(x0 + 16, y + 14,
                                               x1 - x0 - 32, 6), 0u);
        it->v = (int16_t)pm;
        it->ink = UI_C_ACCENT;
    }
}

void nb_page_angle(const nb_t *s, const nb_live_t *l, uint32_t now,
                   nui_page_t *p)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    const naf_live_t *a = &l->ang;
    char t[NUI_TXT];
    char title[NUI_TXT + 4];
    nb_title(s, l, t, sizeof t);
    snprintf(title, sizeof title, "%s %c", t,
             s->aset.axis == NAF_AXIS_Y ? 'Y' : 'X');
    const char *word;
    nui_state_t st;
    nb_state_of(l, &word, &st);
    nui_band(p, title, NULL, 0u, &st);
    const bool too = a->have && hinge_of(s->hinge, a->q) == HINGE_TOO;
    /* Landscape: the two cards side by side, one state line under them. */
    const bool land = p->geo == NUI_GEO_LAND;
    const bool c6 = p->geo == NUI_GEO_PORT;
    const int defl_h = land ? LAND_CARD_H : c6 ? C6_DEFL_H : DEFL_H;
    const int edge_h = land ? LAND_CARD_H : c6 ? C6_EDGE_H : EDGE_H;
    int y = f->body_y;
    int x0 = 0;
    int x1 = 0;
    if (nui_span(f, y, y + defl_h, &x0, &x1)) {
        const int w = land ? (x1 - x0 - 4 - CARD_GAP) / 2 : x1 - x0 - 4;
        nui_item_t *it = nui_add(p, NUI_K_HERO,
                                 gfx_rect_make(x0 + 2, y, w, defl_h), 0u);
        nui_copy(it->text, sizeof it->text, nb_tx(lang, DIAL_N_DEFLECTION));
        it->ink = too ? UI_C_TEXT_FAINT : UI_C_ACCENT;
        it->font = land ? NUI_FONT_N24 : NUI_FONT_N32;
        it->sfont = land ? NUI_FONT_8 : NUI_FONT_12;
        it->flags = NUI_F_MID;
        it->v2 = a->have ? 1 : 0;
        if (a->have) {
            angle_text(a->deg, it->val, sizeof it->val);
            const float arc = s->aset.arc_deg > 0u ? (float)s->aset.arc_deg
                                                   : (float)NAF_ARC_DEFAULT;
            float v = a->deg / arc * 1000.0f;
            v = v > 1000.0f ? 1000.0f : v < -1000.0f ? -1000.0f : v;
            it->v = (int16_t)v;
            if (!land) {
                snprintf(it->sub, sizeof it->sub, "%s %u\xC2\xB0",
                         naf_row_arc(lang), (unsigned)s->aset.arc_deg);
            }
        } else {
            nui_copy(it->val, sizeof it->val, "--");
        }
        nui_copy(it->unit, sizeof it->unit, "\xC2\xB0");
        if (land) {
            x0 += w + CARD_GAP;
        }
    }
    if (!land) {
        y += defl_h + CARD_GAP;
        (void)nui_span(f, y, y + edge_h, &x0, &x1);
    }
    if (x1 > x0) {
        nui_item_t *it = nui_add(p, NUI_K_HERO,
                                 gfx_rect_make(x0 + 2, y, x1 - x0 - 4,
                                               edge_h), 0u);
        nui_copy(it->text, sizeof it->text, nb_tx(lang, DIAL_N_EDGE));
        it->ink = too ? UI_C_TEXT_FAINT : UI_C_TEXT;
        it->font = NUI_FONT_N24;
        it->sfont = land ? NUI_FONT_8 : NUI_FONT_10;
        if (a->have && a->len_mm >= NAF_LEN_MIN) {
            mm_text(naf_edge_mm10(a->deg, a->len_mm), it->val,
                    sizeof it->val);
        } else {
            nui_copy(it->val, sizeof it->val, "--");
        }
        nui_copy(it->unit, sizeof it->unit, "mm");
        if (a->len_mm >= NAF_LEN_MIN && !land) {
            snprintf(it->sub, sizeof it->sub, nb_tx(lang, DIAL_N_LENGTH_MM),
                     (unsigned)a->len_mm);
        }
    }
    y += edge_h + (land ? 0 : CARD_GAP);
    char lines[3][NUI_TXT];
    uint8_t inks[3];
    const unsigned n = state_lines(s, l, lines, inks);
    /* Turned, one line of 6x12 fits between the cards and the strip. */
    const int lh = land ? 12 : LINE_H;
    for (unsigned i = 0u; i < n && y + lh <= f->strip_y; ++i) {
        nui_line(p, y, lh, lines[i], land ? NUI_FONT_6 : NUI_FONT_8, inks[i]);
        y += LINE_P;
    }
    if (!nb_btns_shown(s, now)) {
        btns_hint(s, l, now, p);
        return;
    }
    const nui_btn_t b[2] = {
        { nb_tx(lang, DIAL_N_ZERO), NB_A_ZERO, 0u,
          l->linked ? NUI_F_OFF : 0u },
        { ns_text(lang, NS_TX_SETUP), NB_A_SETUP, 0u,
          l->linked ? NUI_F_OFF : 0u },
    };
    nui_strip(p, b, 2u);
}

/** @brief CALIBRATE's result in landscape, rows 26 to 94: the 6 faces'
 *  |g| in 2 rows of 3, then the verdict and whether it is kept side by
 *  side.  @param c the run @param lang RCNODE_LANG_* @param p the page */
static void cal_result_land(const naf_cal_t *c, uint8_t lang, nui_page_t *p)
{
    const nui_frame_t *f = nui_frame(p->geo);
    nui_line(p, f->body_y, 12, nb_tx(lang, DIAL_N_G_PER_FACE), NUI_FONT_6,
             UI_C_TEXT_DIM);
    int x0 = 0;
    int x1 = 0;
    const int rh = 18;
    const int y0 = f->body_y + 14;
    (void)nui_span(f, y0, y0 + 2 * rh, &x0, &x1);
    x0 += 8;
    x1 -= 8;
    const int cw = (x1 - x0) / 3;
    for (unsigned i = 0u; i < NAF_CAL_STEPS; ++i) {
        nui_item_t *it = nui_add(p, NUI_K_TEXT,
                                 gfx_rect_make(x0 + (int)(i % 3u) * cw,
                                               y0 + (int)(i / 3u) * rh, cw,
                                               rh - 2), 0u);
        snprintf(it->text, sizeof it->text, "%u  %u.%03ug", i + 1u,
                 (unsigned)(c->g_mg[i] / 1000u),
                 (unsigned)(c->g_mg[i] % 1000u));
        it->font = NUI_FONT_8;
        it->ink = c->g_mg[i] != 0u ? UI_C_TEXT : UI_C_TEXT_FAINT;
    }
    const int y = y0 + 2 * rh + 2;
    (void)nui_span(f, y, y + 16, &x0, &x1);
    const int half = (x1 - x0) / 2;
    const char *word[2] = {
        nb_tx(lang, c->ok ? DIAL_N_ACCEPTED : DIAL_N_REFUSED),
        c->ok ? nb_tx(lang, c->saved ? DIAL_N_SAVED : DIAL_N_NOT_SAVED)
              : nb_tx(lang, DIAL_N_CAL_AGAIN),
    };
    const uint8_t ink[2] = {
        c->ok ? UI_C_OK : UI_C_DANGER,
        c->ok && c->saved ? UI_C_TEXT_DIM : UI_C_WARN,
    };
    for (unsigned i = 0u; i < 2u; ++i) {
        nui_item_t *it = nui_add(p, NUI_K_TEXT,
                                 gfx_rect_make(x0 + 4 + (int)i * half, y,
                                               half - 8, 16), 0u);
        nui_copy(it->text, sizeof it->text, word[i]);
        it->font = nui_fit(word[i], half - 8, 16, NUI_FONT_8);
        it->ink = ink[i];
    }
}

/** @brief CALIBRATE's result.  @param s the state @param l the readings
 *  @param p the page */
static void cal_result(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    const naf_cal_t *c = &s->cal;
    if (p->geo == NUI_GEO_LAND) {
        cal_result_land(c, lang, p);
    } else {
        nui_line(p, f->state_y, LINE_H, nb_tx(lang, DIAL_N_G_PER_FACE),
                 NUI_FONT_8, UI_C_TEXT_DIM);
        int x0 = 0;
        int x1 = 0;
        const int rh = 22;
        const int y0 = f->body_y;
        (void)nui_span(f, y0, y0 + 3 * rh, &x0, &x1);
        x0 += 24;
        x1 -= 24;
        const int cw = (x1 - x0) / 2;
        for (unsigned i = 0u; i < NAF_CAL_STEPS; ++i) {
            char v[16];
            snprintf(v, sizeof v, "%u.%03ug", (unsigned)(c->g_mg[i] / 1000u),
                     (unsigned)(c->g_mg[i] % 1000u));
            nui_item_t *it = nui_add(p, NUI_K_TEXT,
                                     gfx_rect_make(x0 + (int)(i % 2u) * cw,
                                                   y0 + (int)(i / 2u) * rh,
                                                   cw, rh - 4), 0u);
            snprintf(it->text, sizeof it->text, "%u  %s", i + 1u, v);
            it->font = NUI_FONT_10;
            it->ink = c->g_mg[i] != 0u ? UI_C_TEXT : UI_C_TEXT_FAINT;
        }
        const int y = y0 + 3 * rh + 6;
        nui_line(p, y, 28,
                 nb_tx(lang, c->ok ? DIAL_N_ACCEPTED : DIAL_N_REFUSED),
                 NUI_FONT_16, c->ok ? UI_C_OK : UI_C_DANGER);
        nui_line(p, y + 32, LINE_H,
                 c->ok ? (c->saved ? nb_tx(lang, DIAL_N_SAVED)
                                   : nb_tx(lang, DIAL_N_NOT_SAVED))
                       : nb_tx(lang, DIAL_N_CAL_AGAIN),
                 NUI_FONT_8, c->ok && c->saved ? UI_C_TEXT_DIM : UI_C_WARN);
    }
    p->back = 0u;   /* DONE leaves: no BACK beside it on the strip */
    if (c->ok) {
        const nui_btn_t b = { nb_tx(lang, DIAL_N_DONE), NB_A_DONE, UI_C_OK,
                              0u };
        nui_strip(p, &b, 1u);
        return;
    }
    const nui_btn_t b[2] = {
        { nb_tx(lang, DIAL_N_AGAIN), NB_A_AGAIN, 0u, 0u },
        { nb_tx(lang, DIAL_N_DONE), NB_A_DONE, 0u, 0u },
    };
    nui_strip(p, b, 2u);
}

/** @brief A CALIBRATE step's texts, the same in every frame. */
typedef struct {
    char    step[NUI_TXT]; /**< STEP 3 / 6 */
    char    hold[NUI_TXT]; /**< HOLD STILL 2s, or TAKEN and the |g| */
    char    why[NUI_TXT];  /**< the next face, or why it began again */
    uint8_t why_ink;       /**< ui_color_id_t of why */
    int16_t bar;           /**< the stillness held so far, permille */
} cal_texts_t;

/** @brief A step's texts.  @param c the run @param a the readings
 *  @param lang RCNODE_LANG_* @param t receives them */
static void cal_texts(const naf_cal_t *c, const naf_live_t *a, uint8_t lang,
                      cal_texts_t *t)
{
    snprintf(t->step, sizeof t->step, nb_tx(lang, DIAL_N_STEP),
             (unsigned)c->step + 1u, (unsigned)NAF_CAL_STEPS);
    if (c->taken) {
        snprintf(t->hold, sizeof t->hold, nb_tx(lang, DIAL_N_TAKEN),
                 (unsigned)(a->cal_mg / 1000u), (unsigned)(a->cal_mg % 1000u));
    } else {
        nui_copy(t->hold, sizeof t->hold, nb_tx(lang, DIAL_N_HOLD_STILL));
    }
    const uint32_t ms = c->taken ? NAF_CAL_MS : a->cal_ms;
    t->bar = (int16_t)(ms >= NAF_CAL_MS ? 1000u : ms * 1000u / NAF_CAL_MS);
    if (c->taken) {
        snprintf(t->why, sizeof t->why, nb_tx(lang, DIAL_N_NEXT_FACE),
                 c->step + 1u < NAF_CAL_STEPS
                     ? nb_tx(lang, naf_cal_name(c->step + 1u, c->turn))
                     : nb_tx(lang, DIAL_N_RESULT));
    } else if (a->cal_why == NAF_WHY_MOVED) {
        snprintf(t->why, sizeof t->why, nb_tx(lang, DIAL_N_MOVED),
                 (unsigned)a->cal_why_mg);
    } else if (a->cal_why == NAF_WHY_GAP) {
        snprintf(t->why, sizeof t->why, "%s", nb_tx(lang, DIAL_N_NO_SAMPLES));
    } else if (a->cal_why == NAF_WHY_WARMING) {
        warm_line(lang, a, t->why, sizeof t->why);
    } else {
        snprintf(t->why, sizeof t->why, nb_tx(lang, DIAL_N_SPREAD),
                 (unsigned)a->cal_spread_mg);
    }
    t->why_ink = !c->taken && a->cal_why != NAF_WHY_NONE ? UI_C_WARN
                                                         : UI_C_TEXT_DIM;
}

/** @brief The step dots.  @param p the page @param c the run @param x the
 *  left @param y the top */
static void cal_dots(nui_page_t *p, const naf_cal_t *c, int x, int y)
{
    nui_item_t *it = nui_add(p, NUI_K_STEPS,
                             gfx_rect_make(x, y, 6 * 24, 14), 0u);
    it->v = (int16_t)c->step;
    it->v2 = (int16_t)NAF_CAL_STEPS;
}

/** @brief The stillness bar.  @param p the page @param t the texts
 *  @param c the run @param r where */
static void cal_bar(nui_page_t *p, const cal_texts_t *t, const naf_cal_t *c,
                    gfx_rect_t r)
{
    nui_item_t *it = nui_add(p, NUI_K_BAR, r, 0u);
    it->v = t->bar;
    it->ink = c->taken ? UI_C_OK : UI_C_ACCENT;
}

/**
 * @brief A step in landscape, rows 26 to 94 between the band and the
 *        strip: STEP n / 6 left of the dots, the face's name, the hold's
 *        line left of its bar, the next face or why it began again.
 * @param p    the page
 * @param c    the run
 * @param t    the texts
 * @param lang RCNODE_LANG_*
 */
static void cal_step_land(nui_page_t *p, const naf_cal_t *c,
                          const cal_texts_t *t, uint8_t lang)
{
    const nui_frame_t *f = nui_frame(p->geo);
    int x0 = 0;
    int x1 = 0;
    int y = f->body_y;
    (void)nui_span(f, y, y + 14, &x0, &x1);
    const int dx = x1 - 8 - 6 * 24;
    nui_item_t *it = nui_add(p, NUI_K_TEXT,
                             gfx_rect_make(x0 + 8, y + 1, dx - x0 - 16, 12),
                             0u);
    nui_copy(it->text, sizeof it->text, t->step);
    it->font = NUI_FONT_6;
    it->ink = UI_C_TEXT_DIM;
    it->flags = NUI_F_LEFT;
    cal_dots(p, c, dx, y);
    y += 15;
    const char *name = nb_tx(lang, naf_cal_name(c->step, c->turn));
    (void)nui_span(f, y, y + 28, &x0, &x1);
    nui_line(p, y, 28, name, nui_fit(name, x1 - x0 - 8, 28, NUI_FONT_16),
             UI_C_ACCENT);
    y += 29;
    (void)nui_span(f, y, y + 12, &x0, &x1);
    const int mid = (x0 + x1) / 2;
    it = nui_add(p, NUI_K_TEXT, gfx_rect_make(x0 + 8, y, mid - x0 - 12, 12),
                 0u);
    nui_copy(it->text, sizeof it->text, t->hold);
    it->font = NUI_FONT_6;
    it->ink = c->taken ? UI_C_OK : UI_C_TEXT;
    it->flags = NUI_F_LEFT;
    cal_bar(p, t, c, gfx_rect_make(mid + 4, y + 2, x1 - 8 - mid - 4, 8));
    y += 13;
    nui_line(p, y, 12, t->why, NUI_FONT_6, t->why_ink);
}

void nb_page_cal(const nb_t *s, const nb_live_t *l, nui_page_t *p)
{
    const nui_frame_t *f = nui_frame(p->geo);
    const uint8_t lang = l->lang;
    const naf_cal_t *c = &s->cal;
    nui_band(p, nb_tx(lang, DIAL_N_CALIBRATE), nb_tx(lang, DIAL_N_BACK),
             NB_A_BACK, NULL);
    if (c->done) {
        cal_result(s, l, p);
        return;
    }
    cal_texts_t t;
    cal_texts(c, &l->ang, lang, &t);
    if (p->geo == NUI_GEO_LAND) {
        cal_step_land(p, c, &t, lang);
    } else {
        nui_line(p, f->state_y, LINE_H, t.step, NUI_FONT_8, UI_C_TEXT_DIM);
        int x0 = 0;
        int x1 = 0;
        int y = f->body_y;
        if (nui_span(f, y, y + 14, &x0, &x1)) {
            cal_dots(p, c, (f->w - 6 * 24) / 2, y);
        }
        y += 20;
        nui_line(p, y, 28, nb_tx(lang, naf_cal_name(c->step, c->turn)),
                 NUI_FONT_16, UI_C_ACCENT);
        y += 34;
        nui_line(p, y, LINE_H, t.hold, c->taken ? NUI_FONT_10 : NUI_FONT_8,
                 c->taken ? UI_C_OK : UI_C_TEXT);
        y += LINE_P + 4;
        if (nui_span(f, y, y + 8, &x0, &x1)) {
            cal_bar(p, &t, c, gfx_rect_make(x0 + 40, y, x1 - x0 - 80, 8));
        }
        y += 14;
        nui_line(p, y, LINE_H, t.why, NUI_FONT_8, t.why_ink);
    }
    const nui_btn_t bt[2] = {
        { nb_tx(lang, DIAL_N_BACK), NB_A_PREV, 0u,
          c->step == 0u ? NUI_F_OFF : 0u },
        { nb_tx(lang, DIAL_N_NEXT), NB_A_NEXT, c->taken ? UI_C_OK : 0u,
          c->taken ? 0u : NUI_F_OFF },
    };
    /* Where BACK is the strip's, it ends CALIBRATE; the step before is
     * the round glass's only. */
    if (f->back_strip) {
        nui_strip(p, &bt[1], 1u);
    } else {
        nui_strip(p, bt, 2u);
    }
}
