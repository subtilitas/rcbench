/**
 * @file
 * @brief RAW DATA of the RECEIVER screen: what it shows and the geometry of
 *        its blocks.  Private to analyser_screen.c (the state) and
 *        analyser_raw.c (the layout and the drawing).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "analyser_lanes_int.h"
#include "analyser_screen.h"
#include "gfx.h"
#include "prog5v_box.h"
#include "rxbus.h"

/** @brief The left card's height, px: to the cards' foot. */
#define ANR_LCARD_H    (UI_FOOTER_FLOOR - ANL_LCARD_Y)
/** @brief The supply box's top: under the lanes, px. */
#define ANR_P5_Y       (LANE_TOP + ROWS * LANE_H + 4)

/** @brief RAW DATA's bytes: the first row's top, px. */
#define RAW_Y       (ANL_LCARD_Y + 48)
#define RAW_PITCH_X 32   /**< A byte's column, 4 cells of 8 x 16, px. */
#define RAW_PITCH_Y 24   /**< A row of eight bytes, px. */
#define RAW_PITCH_TIGHT 18  /**< The same for a frame of over 64 bytes, px. */
#define RAW_ROWS_ROOMY 8    /**< The most rows that keep RAW_PITCH_Y. */
/*
 * The PPM view (rxbus_raw_widths()) stands in the same 240px, in place of the
 * bytes: two rows of header (the sync slot, the mark and its polarity), then
 * the slots in columns of RAW_PPM_COL_ROWS, the second column RAW_PPM_COL_X
 * right of the first.
 */
#define RAW_PPM_HEAD_ROWS 2     /**< Header rows: SYNC, then MARK. */
#define RAW_PPM_COL_ROWS  8     /**< Slots in a column. */
#define RAW_PPM_COL_X     120   /**< The second column's offset, 15 cells, px. */
#define RAW_PPM_RAW_FIXED 5u    /**< Bytes after the slots: sync, mark, polarity. */
#define RAW_BAND_Y  300     /**< The lines under the bytes and the list: the
                                 first one's top, px. */
#define RAW_BAND_PITCH 20   /**< Their pitch, px. */
#define RAW_LINES   4       /**< The lines: bytes, decoder, two of counts. */
#define RAW_LIST_X  (UI_MARGIN + 300)  /**< The pass-through list's left, px. */
#define RAW_LIST_Y  (ANL_LCARD_Y + 14) /**< Its top, px. */

/*
 * RAW DATA's blocks, left to right and top down: the label and the byte
 * grid in the left 278px, the pass-through list from x 308, and under both,
 * from y 300, four lines of 16px at a 20px pitch that end above the supply
 * box at y 380.  The grid takes 8 rows of 24px or 9 of 18px at most; the
 * list 8 rows.
 */
_Static_assert(RAW_Y + (RAW_ROWS_ROOMY - 1) * RAW_PITCH_Y + 16 <= RAW_BAND_Y,
               "eight roomy rows of bytes end above the lines");
_Static_assert(RAW_Y + ((((int)RXBUS_RAW_MAX + 7) / 8) - 1) * RAW_PITCH_TIGHT
                   + 16 <= RAW_BAND_Y,
               "the longest frame's rows end above the lines");
_Static_assert(RAW_Y + (RAW_PPM_HEAD_ROWS + RAW_PPM_COL_ROWS - 1) * RAW_PITCH_TIGHT
                   + 16 <= RAW_BAND_Y,
               "the PPM view's rows end above the lines");
_Static_assert(RAW_PPM_COL_X + 12 * 8 <= 8 * RAW_PITCH_X - 16,
               "the PPM view's second column, 12 cells wide, ends inside the grid");
_Static_assert(RAW_LIST_Y + 28 + 7 * 24 + 16 <= RAW_BAND_Y,
               "eight rows of the list end above the lines");
_Static_assert(RAW_BAND_Y + (RAW_LINES - 1) * RAW_BAND_PITCH + 16 <= ANR_P5_Y,
               "the lines end above the supply box");
_Static_assert(UI_MARGIN + 14 + 7 * RAW_PITCH_X + 16 <= RAW_LIST_X,
               "the byte grid ends left of the list");

/** @brief What RAW DATA shows: the bus, the frame's bytes and the counters. */
typedef struct {
    rxbus_id_t      bus;      /**< the bus shown                          */
    bool            have;     /**< a frame was decoded                    */
    const uint8_t  *raw;      /**< its bytes                              */
    unsigned        raw_len;  /**< how many, 0 to RXBUS_RAW_MAX           */
    rxbus_stats_t   stats;    /**< the decoder's counters                 */
    analyser_line_t line;     /**< the line's counters                    */
    bool            run;      /**< the line listens: the counts are real  */
} analyser_raw_view_t;

/**
 * @brief Draws RAW DATA.
 * @param c The canvas.
 * @param v What it shows.
 */
void analyser_raw_draw(gfx_canvas_t *c, const analyser_raw_view_t *v);
