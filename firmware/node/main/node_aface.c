/**
 * @file node_aface.c
 * @brief The round node's ANGLE faces and its power faces (node_aface.h).
 *
 * Rows of a scene are the M5 Dial's 240 x 240 rows, which dk518_draw.c
 * takes about the middle at 3/2 onto the 360 x 360 glass.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_aface.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "dial_text.h"
#include "node_store.h"
#include "rcnode.h"
#include "ui_theme.h"

_Static_assert(NAF_LEN_MIN == RCNODE_LEN_MIN_MM
               && NAF_LEN_MAX == RCNODE_LEN_MAX_MM,
               "the node's LENGTH takes the panel's rule");

/** @brief A hold's full time, ms: the touch zones' HOLD. */
#define HOLD_MS 1000u
/** @brief A warning's blink: red this long, then dark as long, ms. */
#define BLINK_MS 500u
/** @brief LENGTH steps 1mm up to here, 5mm above, mm. */
#define LEN_FINE_MAX 100u
/** @brief The cell under this reads BATTERY LOW, mV (RCNODE_BAT_LOW_MV). */
#define BATT_LOW_MV 3500u
/** @brief A cell reading under this is no cell: USB, mV. */
#define BATT_NONE_MV 1000u

/** @brief ARC SCALE's choices, °. */
static const uint8_t k_arc[NAF_ARC_N] = { 10u, 20u, 30u, 45u, 60u, 90u };

/** @brief CALIBRATE's faces in the steps' order, acc_cal_face_id_t: +Z
 *         down (screen up), +Z up, +X down (USB-C up), +X up, +Y down
 *         (left edge up on the 1.85), +Y up. */
static const int8_t k_cal_face[NAF_CAL_STEPS] = { 5, 4, 1, 0, 3, 2 };

/** @brief The steps' names, in their order. */
static const dial_text_id_t k_cal_name[NAF_CAL_STEPS] = {
    DIAL_N_FACE_SCREEN_UP, DIAL_N_FACE_SCREEN_DOWN, DIAL_N_FACE_USB_UP,
    DIAL_N_FACE_USB_DOWN, DIAL_N_FACE_LEFT_UP, DIAL_N_FACE_RIGHT_UP,
};

/** @brief The board's screen reads with USB-C at the top: steps 5 and 6
 *         name the other edges (naf_cal_edges()). */
static bool s_edge_swap;
/** @brief The screen's turn, NST_TURN_* (naf_cal_turn()). */
static uint8_t s_turn;

/** @brief The language as the dial texts take it.  @param lang
 *  RCNODE_LANG_* @return DK_LANG_* */
static uint8_t dk(uint8_t lang)
{
    return lang == RCNODE_LANG_DE ? DK_LANG_DE : DK_LANG_EN;
}

/** @brief A word.  @param lang RCNODE_LANG_* @param id the word
 *  @return the text */
static const char *nt(uint8_t lang, dial_text_id_t id)
{
    return dial_text(dk(lang), id);
}

/**
 * @brief Set a body block.
 * @param b     the block
 * @param text  the text
 * @param y     its middle row on the M5's 240 rows
 * @param font  DIAL_FONT_*
 * @param color ui_color_id_t
 * @param kind  DIAL_B_*
 */
static void block(dial_block_t *b, const char *text, int y, uint8_t font,
                  uint8_t color, uint8_t kind)
{
    dk_text_copy(b->text, sizeof b->text, text);
    b->unit[0] = '\0';
    b->y = (int16_t)y;
    b->font = font;
    b->color = color;
    b->lines = 1u;
    b->kind = kind;
}

/** @brief A plain text block.  @param s the scene @param i the block
 *  @param text the text @param y its row @param font DIAL_FONT_*
 *  @param color ui_color_id_t */
static void text(dial_scene_t *s, int i, const char *text, int y,
                 uint8_t font, uint8_t color)
{
    block(&s->block[i], text, y, font, color, DIAL_B_TEXT);
}

/** @brief The two hints.  @param s the scene @param a the first
 *  @param ca its ui_color_id_t @param b the second, in TEXT_FAINT */
static void hints(dial_scene_t *s, const char *a, uint8_t ca, const char *b)
{
    block(&s->hint[0], a, 183, DIAL_FONT_FINE, ca, DIAL_B_TEXT);
    block(&s->hint[1], b, 197, DIAL_FONT_FINE, UI_C_TEXT_FAINT, DIAL_B_TEXT);
}

void naf_set_default(naf_set_t *s)
{
    if (s == NULL) {
        return;
    }
    memset(s, 0, sizeof *s);
    s->axis = NAF_AXIS_X;
    s->len_mm = 0u;
    s->arc_deg = NAF_ARC_DEFAULT;
    s->auto_off = NCORE_AUTO_OFF_MIN_DEFAULT;
    s->dim = NCORE_DIM_S_DEFAULT;
}

/** @brief Whether a value is an ARC SCALE choice.  @param deg the value
 *  @return true when it is */
static bool arc_ok(uint8_t deg)
{
    for (unsigned i = 0u; i < NAF_ARC_N; ++i) {
        if (k_arc[i] == deg) {
            return true;
        }
    }
    return false;
}

bool naf_set_mend(naf_set_t *s)
{
    if (s == NULL) {
        return false;
    }
    naf_set_t d;
    naf_set_default(&d);
    bool ok = true;
    if (s->axis != NAF_AXIS_X && s->axis != NAF_AXIS_Y) {
        s->axis = d.axis;
        ok = false;
    }
    if (!rcnode_len_ok(s->len_mm)) {
        s->len_mm = d.len_mm;
        ok = false;
    }
    if (!arc_ok(s->arc_deg)) {
        s->arc_deg = d.arc_deg;
        ok = false;
    }
    if (!ncore_auto_off_ok(s->auto_off)) {
        s->auto_off = d.auto_off;
        ok = false;
    }
    if (!ncore_dim_ok(s->dim)) {
        s->dim = d.dim;
        ok = false;
    }
    return ok;
}

uint8_t naf_arc_deg(unsigned i)
{
    return i < NAF_ARC_N ? k_arc[i] : (uint8_t)NAF_ARC_DEFAULT;
}

uint16_t naf_len_turn(uint16_t mm, int32_t n)
{
    uint32_t v = mm;
    for (; n > 0 && v < NAF_LEN_MAX; --n) {
        v = v < NAF_LEN_MIN ? NAF_LEN_MIN : v < LEN_FINE_MAX ? v + 1u : v + 5u;
    }
    for (; n < 0 && v > 0u; ++n) {
        v = v <= NAF_LEN_MIN ? 0u : v <= LEN_FINE_MAX ? v - 1u
            : v - 5u < LEN_FINE_MAX ? LEN_FINE_MAX : v - 5u;
    }
    return (uint16_t)(v > NAF_LEN_MAX ? NAF_LEN_MAX : v);
}

int naf_cal_face(unsigned step)
{
    return step < NAF_CAL_STEPS ? k_cal_face[step] : -1;
}

void naf_cal_edges(bool swap)
{
    s_edge_swap = swap;
}

void naf_cal_turn(uint8_t turn)
{
    s_turn = turn < NST_TURN_N ? turn : NST_TURN_NONE;
}

dial_text_id_t naf_cal_name(unsigned step)
{
    if (step >= NAF_CAL_STEPS) {
        return DIAL_N_RESULT;
    }
    dial_text_id_t t = k_cal_name[step];
    if (s_edge_swap) {
        t = t == DIAL_N_FACE_LEFT_UP    ? DIAL_N_FACE_RIGHT_UP
            : t == DIAL_N_FACE_RIGHT_UP ? DIAL_N_FACE_LEFT_UP
                                        : t;
    }
    /* Turned with USB-C at the left, the portrait's left edge is the
     * bottom one; with USB-C at the right, the top one. */
    if (s_turn == NST_TURN_NONE
        || (t != DIAL_N_FACE_LEFT_UP && t != DIAL_N_FACE_RIGHT_UP)) {
        return t;
    }
    const bool left = t == DIAL_N_FACE_LEFT_UP;
    return left == (s_turn == NST_TURN_LEFT) ? DIAL_N_FACE_BOTTOM_UP
                                             : DIAL_N_FACE_TOP_UP;
}

int32_t naf_edge_mm10(float deg, uint16_t len_mm)
{
    if (len_mm < NAF_LEN_MIN || !isfinite(deg)) {
        return 0;
    }
    const double r = (double)deg * 3.14159265358979323846 / 180.0;
    return (int32_t)lround((double)len_mm * sin(r) * 10.0);
}

/** @brief A count of tenths as signed text, "+12.9", "-0.4", "0.0".
 *  @param t10 tenths @param buf the text @param n its size */
static void signed_tenths(int32_t t10, char *buf, size_t n)
{
    const uint32_t a = t10 < 0 ? (uint32_t)(-(int64_t)t10) : (uint32_t)t10;
    snprintf(buf, n, "%s%lu.%lu", t10 > 0 ? "+" : t10 < 0 ? "-" : "",
             (unsigned long)(a / 10u), (unsigned long)(a % 10u));
}

void naf_angle_ring(dial_scene_t *s, float deg, uint8_t arc_deg,
                    uint8_t color)
{
    if (s == NULL) {
        return;
    }
    const int32_t fs = (int32_t)arc_deg * 10;
    int32_t d10 = isfinite(deg) ? (int32_t)lroundf(deg * 10.0f) : 0;
    d10 = d10 > fs ? fs : d10 < -fs ? -fs : d10;
    /* Half a turn at ARC SCALE: the full scale of a turn is twice it. */
    dial_scene_signed_ring(s, 0, d10, 2 * fs, color);
}

void naf_hold_ring(dial_scene_t *s, uint32_t hold_ms)
{
    if (s == NULL || hold_ms < NAF_HOLD_SHOW_MS) {
        return;
    }
    int i = 0;
    for (int k = 0; k < DIAL_RINGS; ++k) {
        if (s->ring[k].used) {
            i = k + 1;
        }
    }
    if (i >= DIAL_RINGS) {
        return;
    }
    s->ring[i].used = true;
    s->ring[i].ccw = false;
    s->ring[i].color = UI_C_TEXT;
    s->ring[i].end = gfx_ring_end(hold_ms < HOLD_MS ? hold_ms : HOLD_MS,
                                  HOLD_MS);
}

/** @brief The hinge's state.  @{ */
#define HG_NONE  0 /**< no frame */
#define HG_OK    1 /**< from NAF_Q_OK */
#define HG_STEEP 2 /**< from NAF_Q_STEEP */
#define HG_BAD   3 /**< under NAF_Q_STEEP */
/** @} */

/** @brief The hinge's state of a reading.  @param a the readings
 *  @return HINGE_* */
static int hinge_of(const naf_live_t *a)
{
    if (!a->have) {
        return HG_NONE;
    }
    return a->q >= NAF_Q_OK ? HG_OK : a->q >= NAF_Q_STEEP ? HG_STEEP
                                                            : HG_BAD;
}

/** @brief The q line, "HINGE STEEP 0.62g".  @param lang RCNODE_LANG_*
 *  @param id the format @param q g @param buf the text @param n its size */
static void q_line(uint8_t lang, dial_text_id_t id, float q, char *buf,
                   size_t n)
{
    snprintf(buf, n, nt(lang, id), (double)q);
}

/** @brief The ZERO hold's body.  @param s the scene @param lang
 *  RCNODE_LANG_* @param hold_ms held so far */
static void zero_hold(dial_scene_t *s, uint8_t lang, uint32_t hold_ms)
{
    char b[DIAL_TXT];
    const uint32_t t = (hold_ms < HOLD_MS ? hold_ms : HOLD_MS) / 100u;
    s->block[1].color = UI_C_TEXT_DIM;
    text(s, 2, nt(lang, DIAL_N_HOLD_TO_ZERO), 140, DIAL_FONT_MID,
         UI_C_ACCENT);
    text(s, 3, "", 149, DIAL_FONT_MID, UI_C_ACCENT);
    snprintf(b, sizeof b, nt(lang, DIAL_N_HOLD_SECS), (unsigned)(t / 10u),
             (unsigned)(t % 10u));
    text(s, 4, b, 162, DIAL_FONT_FINE, UI_C_TEXT_DIM);
    hints(s, nt(lang, DIAL_N_RELEASE_CANCEL), UI_C_TEXT_FAINT, "");
}

/** @brief The line at row 166: a ZERO's answer, the hinge, the cell.
 *  @param s the scene @param lang RCNODE_LANG_* @param f the face's state
 *  @param a the readings @param h HINGE_* */
static void state_line(dial_scene_t *s, uint8_t lang, const naf_face_t *f,
                       const naf_live_t *a, int h)
{
    char b[DIAL_TXT];
    if (f->msg) {
        static const dial_text_id_t k_msg[3] = {
            DIAL_N_ZERO_SET, DIAL_N_ZERO_PANEL, DIAL_N_NO_SENSOR };
        const uint8_t z = f->zero < 3u ? f->zero : NAF_ZERO_NO_FRAME;
        text(s, 4, nt(lang, k_msg[z]), 166, DIAL_FONT_SMALL,
             z == NAF_ZERO_TAKEN ? UI_C_OK : UI_C_WARN);
    } else if (h == HG_BAD || h == HG_STEEP) {
        q_line(lang, h == HG_BAD ? DIAL_N_HINGE_TOO_STEEP
                                    : DIAL_N_HINGE_STEEP, a->q, b, sizeof b);
        text(s, 4, b, 166, DIAL_FONT_FINE,
             h == HG_BAD ? UI_C_DANGER : UI_C_WARN);
    } else if (f->batt_mv >= BATT_NONE_MV && f->batt_mv < BATT_LOW_MV) {
        snprintf(b, sizeof b, nt(lang, DIAL_N_BATT_LOW),
                 (unsigned)(f->batt_mv / 1000u),
                 (unsigned)(f->batt_mv % 1000u / 10u));
        text(s, 4, b, 166, DIAL_FONT_FINE, UI_C_WARN);
    }
}

/** @brief The two hints of the ANGLE face.  @param s the scene
 *  @param lang RCNODE_LANG_* @param f the face's state @param a the
 *  readings @param h HINGE_* */
static void angle_hints(dial_scene_t *s, uint8_t lang, const naf_face_t *f,
                        const naf_live_t *a, int h)
{
    char b[DIAL_TXT];
    if (f->msg && f->zero == NAF_ZERO_TAKEN) {
        hints(s, nt(lang, DIAL_N_SCREEN_ONLY), UI_C_TEXT_FAINT,
              nt(lang, DIAL_N_NOT_SAVED));
        return;
    }
    const char *first = nt(lang, DIAL_N_HINGE_OK);
    uint8_t col = UI_C_OK;
    if (h == HG_NONE) {
        first = nt(lang, DIAL_N_NO_SENSOR);
        col = UI_C_WARN;
    } else if (h == HG_BAD) {
        first = nt(lang, DIAL_N_HINGE_LEVEL);
        col = UI_C_WARN;
    } else if (!a->cal) {
        first = nt(lang, DIAL_N_UNCAL);
        col = UI_C_WARN;
    } else if (h == HG_STEEP) {
        first = nt(lang, DIAL_N_HINGE_LEVEL);
        col = UI_C_WARN;
    }
    const char *second = nt(lang, DIAL_N_HOLD_ZERO);
    if (f->linked && a->len_mm >= NAF_LEN_MIN) {
        snprintf(b, sizeof b, nt(lang, DIAL_N_LENGTH_MM),
                 (unsigned)a->len_mm);
        second = b;
    } else if (f->linked) {
        second = nt(lang, DIAL_N_SETUP_LENGTH);
    }
    hints(s, first, col, second);
}

void naf_angle(dial_scene_t *s, uint8_t lang, const naf_face_t *f,
               const naf_live_t *a)
{
    if (s == NULL || f == NULL || a == NULL) {
        return;
    }
    char num[16];
    const int h = hinge_of(a);
    const bool set = f->msg && f->zero == NAF_ZERO_TAKEN;
    const uint8_t col = h == HG_BAD || h == HG_NONE ? UI_C_TEXT_DIM
                        : set ? UI_C_OK : UI_C_ACCENT;
    s->face = DIAL_FACE_ANGLE;
    text(s, 0, nt(lang, DIAL_N_DEFLECTION), 83, DIAL_FONT_FINE,
         UI_C_TEXT_DIM);
    if (h == HG_NONE) {
        snprintf(num, sizeof num, "--");
    } else {
        /* Tenths kept in -180.0 to 179.9: 179.96 reads -180.0. */
        long t = lroundf(a->deg * 10.0f);
        t = ((t + 1800L) % 3600L + 3600L) % 3600L - 1800L;
        signed_tenths((int32_t)t, num, sizeof num);
    }
    block(&s->block[1], num, 106, DIAL_FONT_NUM, col, DIAL_B_NUMBER);
    if (h != HG_NONE) {
        dk_text_copy(s->block[1].unit, sizeof s->block[1].unit,
                     "\xC2\xB0");
    }
    if (a->len_mm >= NAF_LEN_MIN) {
        char mm[24];
        text(s, 2, nt(lang, DIAL_N_EDGE), 132, DIAL_FONT_FINE,
             UI_C_TEXT_DIM);
        if (h == HG_NONE) {
            snprintf(mm, sizeof mm, "--mm");
        } else {
            char t[12];
            signed_tenths(naf_edge_mm10(a->deg, a->len_mm), t, sizeof t);
            snprintf(mm, sizeof mm, "%smm", t);
        }
        text(s, 3, mm, 149, DIAL_FONT_MID, col);
    } else {
        text(s, 2, nt(lang, DIAL_N_NO_LENGTH), 140, DIAL_FONT_FINE,
             UI_C_TEXT_DIM);
    }
    naf_angle_ring(s, h == HG_NONE ? 0.0f : a->deg, f->arc_deg,
                   h == HG_BAD ? UI_C_DANGER : set ? UI_C_OK
                                                      : UI_C_ACCENT);
    state_line(s, lang, f, a, h);
    angle_hints(s, lang, f, a, h);
    if (!f->linked && f->hold_ms >= NAF_HOLD_SHOW_MS) {
        zero_hold(s, lang, f->hold_ms);
    }
}

/** @brief |g| in mg as "1.003".  @param mg the value @param buf the text
 *  @param n its size */
static void g_text(uint16_t mg, char *buf, size_t n)
{
    snprintf(buf, n, "%u.%03u", (unsigned)(mg / 1000u),
             (unsigned)(mg % 1000u));
}

/** @brief CALIBRATE's result.  @param s the scene @param lang
 *  RCNODE_LANG_* @param c the progress */
static void cal_result(dial_scene_t *s, uint8_t lang, const naf_cal_t *c)
{
    char g[NAF_CAL_STEPS][8];
    char row[DIAL_TXT];
    for (unsigned i = 0u; i < NAF_CAL_STEPS; ++i) {
        g_text(c->g_mg[i], g[i], sizeof g[i]);
    }
    text(s, 0, nt(lang, DIAL_N_G_PER_FACE), 82, DIAL_FONT_FINE,
         UI_C_TEXT_DIM);
    for (int r = 0; r < 2; ++r) {
        const unsigned b = 3u * (unsigned)r;
        snprintf(row, sizeof row, "%.7s  %.7s  %.7s", g[b], g[b + 1u],
                 g[b + 2u]);
        text(s, 1 + r, c->ok ? row : "", 100 + 18 * r, DIAL_FONT_SMALL,
             UI_C_TEXT);
    }
    text(s, 3, nt(lang, c->ok ? DIAL_N_ACCEPTED : DIAL_N_REFUSED), 144,
         DIAL_FONT_MID, c->ok ? UI_C_OK : UI_C_DANGER);
    text(s, 4, nt(lang, !c->ok ? DIAL_N_CAL_AGAIN
                       : c->saved ? DIAL_N_SAVED : DIAL_N_NOT_SAVED),
         164, DIAL_FONT_FINE, UI_C_TEXT_FAINT);
    s->ring[0].used = true;
    s->ring[0].color = c->ok ? UI_C_OK : UI_C_DANGER;
    s->ring[0].end = GFX_RING_TURN;
    hints(s, nt(lang, DIAL_N_PRESS_DONE), UI_C_ACCENT, "");
}

void naf_cal(dial_scene_t *s, uint8_t lang, const naf_cal_t *c,
             const naf_live_t *a)
{
    if (s == NULL || c == NULL || a == NULL) {
        return;
    }
    char b[DIAL_TXT];
    s->face = DIAL_FACE_OTHER;
    s->pill = DIAL_PILL_NONE;
    s->has_title = true;
    dk_text_copy(s->title, sizeof s->title, nt(lang, DIAL_N_CALIBRATE));
    if (c->done) {
        cal_result(s, lang, c);
        return;
    }
    const unsigned st = c->step < NAF_CAL_STEPS ? c->step : 0u;
    snprintf(b, sizeof b, nt(lang, DIAL_N_STEP), st + 1u, NAF_CAL_STEPS);
    text(s, 0, b, 84, DIAL_FONT_SMALL, UI_C_TEXT_DIM);
    text(s, 1, nt(lang, naf_cal_name(st)), 111, DIAL_FONT_BIG, UI_C_TEXT);
    s->ticks = NAF_CAL_STEPS;
    s->tick_cur = (uint8_t)st;
    s->ring[0].used = true;
    if (c->taken) {
        snprintf(b, sizeof b, nt(lang, DIAL_N_TAKEN),
                 (unsigned)(a->cal_mg / 1000u),
                 (unsigned)(a->cal_mg % 1000u));
        text(s, 2, b, 140, DIAL_FONT_SMALL, UI_C_OK);
        snprintf(b, sizeof b, nt(lang, DIAL_N_NEXT_FACE),
                 nt(lang, naf_cal_name(st + 1u)));
        text(s, 3, b, 158, DIAL_FONT_FINE, UI_C_TEXT_DIM);
        s->ring[0].color = UI_C_OK;
        s->ring[0].end = GFX_RING_TURN;
        hints(s, nt(lang, DIAL_N_PRESS_NEXT), UI_C_ACCENT,
              dial_text(dk(lang), DIAL_HOLD_CANCEL));
        return;
    }
    text(s, 2, nt(lang, DIAL_N_HOLD_STILL), 140, DIAL_FONT_SMALL,
         UI_C_ACCENT);
    snprintf(b, sizeof b, nt(lang, DIAL_N_SPREAD),
             (unsigned)a->cal_spread_mg);
    text(s, 3, b, 158, DIAL_FONT_FINE, UI_C_TEXT_FAINT);
    s->ring[0].color = UI_C_ACCENT;
    s->ring[0].end = gfx_ring_end(a->cal_ms < NAF_CAL_MS ? a->cal_ms
                                                         : NAF_CAL_MS,
                                  NAF_CAL_MS);
    hints(s, nt(lang, DIAL_N_NEXT_AFTER), UI_C_TEXT_FAINT,
          dial_text(dk(lang), DIAL_HOLD_CANCEL));
}

void naf_len_face(dial_scene_t *s, uint8_t lang, uint16_t mm, uint16_t was)
{
    if (s == NULL) {
        return;
    }
    const dial_value_t v = {
        .have = true,
        .value = mm,
        .min = 0,
        .max = NAF_LEN_MAX,
        .step = mm < LEN_FINE_MAX ? 1 : 5,
        .was = was,
        .decimals = 0u,
        .unit = "mm",
        .limit = mm >= NAF_LEN_MAX,
        .set = false,
    };
    dial_scene_value(s, dk(lang), &v);
}

const char *naf_row_axis(uint8_t lang)
{
    return nt(lang, DIAL_N_ROW_AXIS);
}

const char *naf_row_len(uint8_t lang)
{
    return nt(lang, DIAL_N_ROW_LENGTH);
}

const char *naf_row_arc(uint8_t lang)
{
    return nt(lang, DIAL_N_ROW_ARC);
}

const char *naf_row_auto_off(uint8_t lang)
{
    return nt(lang, DIAL_N_ROW_AUTO_OFF);
}

const char *naf_row_dim(uint8_t lang)
{
    return nt(lang, DIAL_N_ROW_DIM);
}

const char *naf_row_turn(uint8_t lang)
{
    return nt(lang, DIAL_N_ROW_TURN);
}

const char *naf_row_cal(uint8_t lang)
{
    return nt(lang, DIAL_N_CALIBRATE);
}

void naf_value(uint8_t lang, char kind, unsigned v, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return;
    }
    const char *off = dial_text(dk(lang), DIAL_SWOFF_OFF);
    switch (kind) {
    case 'a':
        snprintf(buf, n, "%c", v == NAF_AXIS_Y ? 'Y' : 'X');
        break;
    case 'l':
        if (v == 0u) {
            snprintf(buf, n, "%s", nt(lang, DIAL_N_NONE));
        } else {
            snprintf(buf, n, "%umm", v);
        }
        break;
    case 'r':
        snprintf(buf, n, "%u\xC2\xB0", v);
        break;
    case 'o':
        if (v == 0u) {
            snprintf(buf, n, "%s", off);
        } else {
            snprintf(buf, n, "%umin", v);
        }
        break;
    case 'd':
        if (v == 0u) {
            snprintf(buf, n, "%s", off);
        } else {
            snprintf(buf, n, "%us", v);
        }
        break;
    case 't':
        snprintf(buf, n, "%s", nt(lang, v == NST_TURN_LEFT ? DIAL_N_TURN_LEFT
                                  : v == NST_TURN_RIGHT ? DIAL_N_TURN_RIGHT
                                                        : DIAL_N_TURN_NONE));
        break;
    default:
        snprintf(buf, n, "%s", nt(lang, v != 0u ? DIAL_N_CALIBRATED
                                                : DIAL_N_UNCAL));
        break;
    }
}

void naf_power(dial_scene_t *s, uint8_t lang, const ncore_latch_out_t *o,
               const char *title, uint16_t batt_mv, uint32_t now_ms)
{
    if (s == NULL || o == NULL) {
        return;
    }
    s->pill = DIAL_PILL_NONE;
    s->face = DIAL_FACE_OTHER;
    s->has_title = title != NULL && title[0] != '\0';
    dk_text_copy(s->title, sizeof s->title, title != NULL ? title : "");
    if (o->msg == NCORE_LM_WARN || o->msg == NCORE_LM_ASK) {
        dial_face_view_t v;
        memset(&v, 0, sizeof v);
        v.name = title;
        v.off = o->msg == NCORE_LM_WARN ? DIAL_OFF_WARN : DIAL_OFF_ASK;
        v.off_lit = (now_ms / BLINK_MS) % 2u == 0u;
        v.off_focus = o->focus_off;
        v.off_secs = o->secs;
        dial_scene_switch_off(s, dk(lang), &v);
        return;
    }
    if (o->msg == NCORE_LM_EMPTY) {
        char b[DIAL_TXT];
        block(&s->block[0], nt(lang, DIAL_N_BATT_EMPTY), 104, DIAL_FONT_MID,
              UI_C_DANGER, DIAL_B_TEXT);
        s->block[0].lines = 2u;
        snprintf(b, sizeof b, "%u.%02uV", (unsigned)(batt_mv / 1000u),
                 (unsigned)(batt_mv % 1000u / 10u));
        text(s, 1, b, 134, DIAL_FONT_MID, UI_C_TEXT);
        text(s, 2, nt(lang, DIAL_N_SWITCHING_OFF), 160, DIAL_FONT_SMALL,
             UI_C_TEXT_DIM);
        s->ring[0].used = true;
        s->ring[0].color = UI_C_DANGER;
        s->ring[0].end = GFX_RING_TURN;
        hints(s, nt(lang, DIAL_N_CHARGE_USB), UI_C_TEXT_FAINT, "");
        return;
    }
    if (o->msg == NCORE_LM_ON_USB) {
        text(s, 0, nt(lang, DIAL_N_ON_USB), 100, DIAL_FONT_MID, UI_C_WARN);
        block(&s->block[1], nt(lang, DIAL_N_UNPLUG), 132, DIAL_FONT_SMALL,
              UI_C_TEXT, DIAL_B_TEXT);
        s->block[1].lines = 2u;
        text(s, 2, nt(lang, DIAL_N_LINK_ENDED), 162, DIAL_FONT_FINE,
             UI_C_TEXT_DIM);
        s->deco = DIAL_DECO_WAIT;
        return;
    }
    text(s, 0, nt(lang, DIAL_N_SWITCHING_OFF), 120, DIAL_FONT_MID,
         UI_C_TEXT_DIM);
}
