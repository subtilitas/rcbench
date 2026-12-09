/**
 * @file node_aface.c
 * @brief The angle role's settings, travel and CALIBRATE's steps for the
 *        touch-face boards' screens (node_aface.h).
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

/** @brief LENGTH steps 1mm up to here, 5mm above, mm. */
#define LEN_FINE_MAX 100u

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

/** @brief The hinge's state.  @{ */
#define HG_NONE  0 /**< no frame */
#define HG_OK    1 /**< from NAF_Q_OK */
#define HG_STEEP 2 /**< from NAF_Q_STEEP */
#define HG_BAD   3 /**< under NAF_Q_STEEP */
/** @} */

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

