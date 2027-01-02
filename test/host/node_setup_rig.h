/**
 * @file
 * @brief The taps the suites of the display node's SETUP share
 *        (test_node_setup.c, test_node_setup_board.c): a splash, SETUP
 *        opened from it, a row by its number, the keys of the two pads.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "greatest.h"

#include "node_setup.h"

/** @brief A splash at 1000ms with the defaults. */
static inline void start(ns_t *s, uint8_t lang)
{
    nst_vals_t v;
    memset(&v, 0, sizeof v);
    v.shunt = RCNODE_SHUNT_DEF_UOHM;
    v.factor = RCNODE_FACTOR_ONE;
    const uint8_t fw[4] = { 0u, 23u, 17u, 0u };
    ns_init(s, &v, lang, fw, 1000u);
}

/** @brief Tap the middle of a target. */
static inline ns_act_t tap(ns_t *s, int t, uint32_t now)
{
    gfx_rect_t r;
    if (!ns_box(s, t, &r)) {
        T_FAIL("target %d has no box in mode %d", t, s->mode);
        return NS_ACT_NONE;
    }
    return ns_tap(s, r.x + r.w / 2, r.y + r.h / 2, now);
}

/** @brief SETUP opened from a fresh splash: page 1. */
static inline void open_setup(ns_t *s, uint8_t lang)
{
    start(s, lang);
    (void)tap(s, NS_T_SETUP, 2000u);
}

/** @brief The list page's slot that shows a row. */
static inline int slot_of(const ns_t *s, int row)
{
    for (int i = 0; i < 3; ++i) {
        if (ns_list_row(s, i) == row) {
            return NS_T_ROW0 + i;
        }
    }
    return -1;
}

/**
 * @brief Open a row from SETUP's page 1: PAGE until a page shows it, then
 *        tap it.
 * @param s The state.  @param row 0 to 2, NS_ROW_*.
 * @return What the tap asked.
 */
static inline ns_act_t open_row(ns_t *s, int row)
{
    for (int k = 0; k < 4 && slot_of(s, row) < 0; ++k) {
        (void)tap(s, NS_T_PAGE, 3000u);
    }
    const int t = slot_of(s, row);
    if (t < 0) {
        T_FAIL("row %d is on no page", row);
        return NS_ACT_NONE;
    }
    return tap(s, t, 3000u);
}

/** @brief A keyboard key, the page changed first when it is not on show. */
static inline void key(ns_t *s, int k, uint32_t now)
{
    gfx_rect_t r;
    if (!ns_box(s, NS_T_KEY0 + k, &r)) {
        (void)tap(s, NS_T_KEY0 + NS_KB_PAGE, now);
    }
    (void)tap(s, NS_T_KEY0 + k, now);
}

/** @brief Type a text on the name keyboard. */
static inline void type(ns_t *s, const char *text, uint32_t now)
{
    for (const char *p = text; *p != '\0'; ++p) {
        int k = -1;
        if (*p == ' ') {
            k = NS_KB_SPACE;
        } else {
            for (int i = 0; i < NS_KB_CHARS; ++i) {
                if (i != NS_KB_DEL && ns_kb_label(s, i)[0] == *p) {
                    k = i;
                }
            }
        }
        if (k < 0) {
            T_FAIL("no key for '%c'", *p);
            return;
        }
        key(s, k, now);
    }
}

/** @brief Type digits on the keypad. */
static inline void digits(ns_t *s, const char *d, uint32_t now)
{
    for (const char *p = d; *p != '\0'; ++p) {
        (void)tap(s, NS_T_KEY0 + (*p - '0'), now);
    }
}

/** @brief A scan result with INA228s at 0x40 and 0x45, other parts at
 *         0x18 and 0x38. */
static inline nscan_t scan_result(void)
{
    nscan_t r;
    memset(&r, 0, sizeof r);
    r.done = true;
    const uint8_t a[] = { 0x18u, 0x38u, 0x40u, 0x45u };
    for (size_t i = 0; i < sizeof a; ++i) {
        r.answered[a[i] >> 3] = (uint8_t)(r.answered[a[i] >> 3] | (1u << (a[i] & 7u)));
    }
    r.ina228[0x40 >> 3] = (uint8_t)((1u << (0x40 & 7u)) | (1u << (0x45 & 7u)));
    r.n = 4u;
    r.n_ina228 = 2u;
    return r;
}
