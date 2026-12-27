/**
 * @file
 * @brief RECEIVER's screen guide: what analyser_screen.c tells it, and its
 *        pages (help_receiver.c).  Private to the two.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "analyser_screen.h"
#include "gfx.h"

struct ui_help_page;

/** @brief What the guide marks of the screen, in body coordinates. */
typedef struct {
    int        pane;   /**< the pane shown, ANALYSER_PANE_*                 */
    bool       list;   /**< a list is open: no guide                        */
    gfx_rect_t tab_map; /**< the tab MAPPING                                */
    gfx_rect_t bus_at; /**< the bus face                                    */
    gfx_rect_t port;   /**< the port face                                   */
    gfx_rect_t state;  /**< the state word's box                            */
    gfx_rect_t counts; /**< the counters, BUS to LINE ERR                   */
} analyser_help_view_t;

/**
 * @brief What the screen shows now, for its guide (analyser_screen.c).
 * @param out Takes it.
 */
void analyser_help_view(analyser_help_view_t *out);

/**
 * @brief The guide's pages now: the line and the pane with the dock on the
 *        right, the signal and the pass-through with it on the left; 0 while
 *        a list is open, and without a page whose dock covers DISARM,
 *        PASS-THROUGH OFF or a supply's OFF.
 * @return The count.
 */
int receiver_help_count(void);

/**
 * @brief Page @p i of those receiver_help_count() counts.
 * @param i   The page, from 0.
 * @param out The page, filled.
 * @return False past the last page.
 */
bool receiver_help_page(int i, struct ui_help_page *out);
