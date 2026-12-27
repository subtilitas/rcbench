/**
 * @file
 * @brief SUMMARY of a batch, the files between them: plane_sum_page.c what
 *        shows and what a tap does, plane_sum_draw.c the drawing.  The model
 *        is shared/plane's plane_sum.h.
 *
 * It shows in two places.  At the END of a batch it is the first view, the
 * list of the servos with their REPEAT the second.  PLANE_PAGE_SUMMARY shows
 * the batch of a file: RUNS' last one, or one opened in LOGS; it is read only.
 * SUMMARY itself drives nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "plane_batch_int.h"
#include "plane_sum.h"

/** @brief SUMMARY's head's height, px. */
#define PS_HEAD_H 44
/** @brief The columns' head's, px. */
#define PS_COL_H 40
/** @brief A row's, px. */
#define PS_ROW_H 40
/** @brief Rows at most: 5 pairs of a glider, and its 6 single servos two a
 *         row. */
#define PS_LINES 8
/** @brief A side's column: its left edge, its width. */
#define PS_LEFT_X 236
#define PS_RIGHT_X 494        /**< see PS_LEFT_X */
#define PS_SIDE_W 240         /**< see PS_LEFT_X */
/** @brief A row's ">", the sign that a tap opens it: its left edge from the
 *         row's right one, and the room it takes with the space before it. */
#define PS_SIGN_IN 16
#define PS_SIGN_W  24         /**< see PS_SIGN_IN */
/** @brief The difference's, and the second single servo's figures'. */
#define PS_DIFF_X 740
#define PS_DIFF_W 270         /**< see PS_DIFF_X */

_Static_assert(PS_HEAD_H + PS_COL_H + PS_LINES * PS_ROW_H + 22 <= PL_CH,
               "the rows and the line under them end over the footer");

/** @brief What shows. */
typedef enum {
    PS_VIEW_ALL = 0, /**< every row                       */
    PS_VIEW_LIST,    /**< the END's list, with REPEAT     */
    PS_VIEW_ONE,     /**< one row with all of its figures */
} ps_view_t;

/** @brief The page's state. */
typedef struct {
    uint8_t     view;      /**< a ps_view_t                               */
    uint8_t     row;       /**< PS_VIEW_ONE's row                         */
    uint8_t     file;      /**< PLANE_PAGE_SUMMARY: a pb_file_t           */
    uint16_t    number;    /**< its batch                                 */
    uint8_t     bad_st;    /**< PB_FILE_BAD: a plane_st_t                 */
    plane_file_res_t bad;  /**< and what is wrong with the file           */
    plane_sum_t sum;       /**< ps_sum()'s                                */
    plane_t     then;      /**< the plane as the batch has it             */
} ps_t;

/** @brief The one instance, plane_sum_page.c's. */
extern ps_t ps;

/* --------------------------------------------------- plane_sum_page.c */

/** @brief Whether SUMMARY shows: on its page, or at the END of a batch while
 *         its list does not.  @return true when SUMMARY shows */
bool ps_shows(void);
/** @brief Whether it is of a batch that can go on: at the END.
 *  @return true when it is of a batch that can go on */
bool ps_live(void);
/** @brief The rows it is of.  @return They. */
const plane_batch_data_t *ps_data(void);
/** @brief Whether they are of the plane's last batch.
 *  @return true when they are of the plane's last batch */
bool ps_last(void);
/** @brief The summary, made anew.  @return It; no rows while the file is not
 *         read. */
const plane_sum_t *ps_sum(void);
/** @brief The place of a row.
 *  @param s The summary.  @param i The row, from 0.
 *  @return It; the right half for the second single servo of a line. */
gfx_rect_t ps_row_rect(const plane_sum_t *s, int i);
/** @brief Where a tap opens a row: the row with the gap to the next one, so no
 *         tap between two rows is lost.
 *  @param s The summary.  @param i The row, from 0.
 *  @return The rectangle a tap is taken on. */
gfx_rect_t ps_row_hit(const plane_sum_t *s, int i);
/** @brief The card of a side of a row's page.  @param i 0 left, 1 right.
 *  @return The card's rectangle. */
gfx_rect_t ps_card_rect(int i);
/** @brief The controls.
 *  @param out Receives them.  @param n Entries in it.  @param max Its room.
 *  @return Entries in it now. */
int ps_parts(plane_part_t *out, int n, int max);
/** @brief A control tapped.  @param p It.  @return false for another's. */
bool ps_act(const plane_part_t *p);
/** @brief A control's words.  @param id The control.  @param arg Its argument.
 *  @param buf Room for a text that is put together.  @param n Its bytes.
 *  @return The text; "" for another's. */
const char *ps_label(plane_ctl_id_t id, int arg, char *buf, size_t n);
/** @brief The END comes: SUMMARY is its first view. */
void ps_reset(void);
/** @brief A batch's file shown on PLANE_PAGE_SUMMARY.
 *  @param number The batch. */
void ps_open(unsigned number);
/** @brief One level up: from a row to all of them.  @return false where all of
 *         them show. */
bool ps_back(void);
/** @brief A row's name: "AILERONS OUTER" for a pair, the position's for a
 *         single one.
 *  @param w The row.  @param buf Room.  @param n Its bytes.
 *  @return The name, in @p buf or static text. */
const char *ps_row_name(const plane_sum_row_t *w, char *buf, size_t n);

/* --------------------------------------------------- plane_sum_draw.c */

/** @brief SUMMARY, or one row of it.  @param c The canvas of the body. */
void ps_draw(gfx_canvas_t *c);
/** @brief SUMMARY and LIST over the END's list.  @param c The canvas. */
void ps_draw_views(gfx_canvas_t *c);
