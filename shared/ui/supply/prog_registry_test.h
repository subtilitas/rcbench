/**
 * @file
 * @brief The test seam of prog_registry.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "prog_registry.h"

/**
 * @brief For the tests: the lists are built from @p count rows of @p rows; NULL
 *  goes back to the table as it ships.
 *
 * @param rows the rows; NULL for the table as it ships
 * @param count how many
 */
void prog_registry_use(const prog_reg_row_t *rows, size_t count);

/**
 * @brief Checks @p n rows of @p rows: every field filled and in range, names in
 * the language in force, no two rows of one list named alike, no list over
 * PROG_LIST_MAX, each row laid out as its device's host draws it.  The first fault found, with its row in @p at (may be
 * NULL); PROG_REG_OK with @p at untouched for a sound table.
 *
 * @param rows the rows
 * @param n how many
 * @param at receives the row of the fault; may be NULL
 * @return the first fault found
 */
prog_reg_fault_t prog_reg_check(const prog_reg_row_t *rows, size_t n,
                                size_t *at);

/**
 * @brief Whether a row that opens @p ps is full width.
 *
 * @param ps the page set
 * @return true when a row that opens @p ps is full width
 */
bool prog_reg_full_width(const prog_page_set_t *ps);

/**
 * @brief The lowest link_cap_t bit row @p i needs and @p caps lacks; 0 none.
 *
 * @param row the row
 * @param caps the IOmcu's capability bits
 * @return the bit
 */
uint16_t prog_reg_missing(const prog_reg_row_t *row, uint16_t caps);

/**
 * @brief A capability bit's name as the link names it ("SERVO PWM"), the same
 *  in every language; "" for a bit with no name, or for 0.
 *
 * @param bit the bit
 * @return its name
 */
const char *prog_reg_cap_name(uint16_t bit);

/**
 * @brief The list was rebuilt (a search, another language): back to its top.
 *
 * @param v the view
 */
void prog_view_top(prog_view_t *v);

/**
 * @brief Whether the bar is drawn: SEARCH, or a list longer than the area.
 *
 * @param v the view
 * @param l the list
 * @return true when the bar is drawn
 */
bool prog_view_has_bar(const prog_view_t *v, const prog_list_t *l);

/**
 * @brief The entries shown from the top, at least 1 for a list that has one.
 *
 * @param v the view
 * @param l the list
 * @return the entries
 */
int prog_view_shown(const prog_view_t *v, const prog_list_t *l);

/**
 * @brief SEARCH on the bar, PROG_VIEW_SEARCH_W wide from the left.
 * @param v the view
 * @param l the list it shows
 * @return its rectangle; empty when not drawn
 */
gfx_rect_t prog_view_search_rect(const prog_view_t *v, const prog_list_t *l);

/**
 * @brief "^" on the bar, PROG_VIEW_KEY_W wide, 8px left of "v".
 * @param v the view
 * @param l the list it shows
 * @return its rectangle; empty when the list does not page
 */
gfx_rect_t prog_view_up_rect(const prog_view_t *v, const prog_list_t *l);

/**
 * @brief "v" on the bar, PROG_VIEW_KEY_W wide at the right.
 * @param v the view
 * @param l the list it shows
 * @return its rectangle; empty when the list does not page
 */
gfx_rect_t prog_view_down_rect(const prog_view_t *v, const prog_list_t *l);
