/**
 * @file outputs_grid_layout.h
 * @brief The grid view's layout: its left column, its pin grid and its
 *        list, which the node view (outputs_node_draw.c) shares, and the
 *        board switch's place in every view.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "link_pages_prog.h"
#include "out_bind.h"
#include "outputs_screen_int.h"
#include "ui_layout.h"

/** @brief The screen's width: the panel's 1024px. */
#define SCREEN_W UI_PANEL_W
#define SCREEN_H UI_BODY_H    /**< The body under the band: 540px. */
#define MAX_FBS  3     /**< Framebuffers the chrome is cached for. */

/** @brief The count under the protocol list ("4 OF 8 PINS"), and under it
 *  the channels a pin carries, for a protocol of more than one. */
#define COUNT_Y  (DD_Y + DD_H + 8)
#define CHAN_Y   (COUNT_Y + 24) /**< The channels line. */

/** @brief Why no pin can be ticked: two lines OU_LINE apart under the
 *  counts. */
#define REASON_Y (CHAN_Y + 26)

/**
 * @brief UNBIND ALL PINS, shown only while the pages read describe no
 *        binding: held for UI_HOLD_S, it writes a binding with no pin.
 *        Below the reason's second line, 300 x 56px; its label on two
 *        lines where it needs them.
 */
#define CLR_Y    (REASON_Y + 2 * OU_LINE + 8)
#define CLR_H    UI_BTN_H_TALL /**< Its height, px (8.4mm). */

/** @brief LAST WRITE, and under it the result in OU_FONT_HEAD on one line,
 *  or two RESULT_PITCH apart where it is wider than the column; the last
 *  ends at OU_FOOT.  LAST_Y is the label's top over two lines, the
 *  highest it goes. */
#define RESULT_PITCH 40       /**< The result's line pitch, px. */
/** @brief The result's first of two lines. */
#define RESULT_Y (OU_FOOT - RESULT_PITCH - 36)
#define LAST_ABOVE 26  /**< LAST WRITE's top over the result's. */
#define LAST_Y   (RESULT_Y - LAST_ABOVE) /**< LAST WRITE over two lines. */

_Static_assert(CLR_Y + CLR_H + 8 <= LAST_Y,
               "UNBIND ALL PINS ends above LAST WRITE");

/*
 * The pins: four columns of seven, filled down each column so a column is a
 * run of consecutive GPIOs.  Twenty-six pins leave the last two cells empty,
 * which is better than a grid that has to be read across.
 *
 * A cell is 167 x 64px (25.1 x 9.6mm): seven rows 6px apart from y 8
 * end at body y 492, 4px above the alert band; four columns 8px apart
 * from x 324 end 8px from the screen's right edge.  The tick box is
 * 24px, the pin name beside it in OU_FONT_PIN ("GPIO 28", 112px, ends
 * 154px in), and the line under them in OU_FONT_FINE from 8px in holds
 * 18 cells (144px) inside the cell: "PWM CH OF GPIO 0", "KANAL VON
 * GPIO 13" and "DSHOT600 BIDIR" whole.
 */
#define GRID_X   (COL_X + COL_W + 8) /**< The grid's left edge. */
/** @brief The pin grid's width, to 8px from the right edge: 692px. */
#define GRID_W   (SCREEN_W - 8 - GRID_X)
#define GRID_Y   8            /**< Its top. */
#define GRID_COLS 4           /**< Columns of cells. */
#define GRID_ROWS 7           /**< Cells down a column. */
#define CELL_GAP 8     /**< Between columns, px. */
#define ROW_GAP  6     /**< Between rows, px. */
/** @brief A cell's width: 167px. */
#define CELL_W   ((GRID_W - (GRID_COLS - 1) * CELL_GAP) / GRID_COLS)
#define CELL_H   64           /**< Its height, px (9.6mm). */
#define BOX      24           /**< The tick box, px. */
#define CELL_PAD 8     /**< The tick box and the sub-line from the edge. */
#define CELL_LABEL_Y 44 /**< The sub-line's top in the cell. */
#define CELL_CELLS 18  /**< The sub-line's cells of OU_FONT_FINE. */

_Static_assert(CELL_PAD + BOX + 10 + 7 * 16 + 4 <= CELL_W,
               "a pin name (GPIO 28) ends 4px inside its cell");

_Static_assert(GRID_Y + GRID_ROWS * CELL_H + (GRID_ROWS - 1) * ROW_GAP
                   <= OU_FOOT,
               "the grid's last row ends above the alert band");
_Static_assert(CELL_H >= UI_TAP_MIN && CELL_W >= UI_TAP_MIN,
               "a cell is a finger wide and tall");
_Static_assert(CELL_PAD + CELL_CELLS * 8 < CELL_W - 8,
               "the sub-line ends inside the cell, left of its chamfer");

/*
 * The dropdown, when it is open, covers the pins: the protocols in a
 * column of 48px rows (UI_TAP_MIN) from the face's top, and the PROG PORT
 * entries in a second column of the same rows beside it, the list
 * 600 x 392px with them.  With its 4px margins and 4px shadow the list
 * ends at body y 440, above the alert band.
 */
#define POP_X    COL_X        /**< The open list's left edge. */
#define POP_W    COL_W        /**< A column's width, px. */
#define POP_Y    DD_Y         /**< Its top: the face's. */
#define POP_ROW  UI_TAP_MIN   /**< A row, px. */

_Static_assert(POP_Y + (int)OUTBIND_LIST_ROWS * POP_ROW + 8 + 4 <= OU_FOOT,
               "the protocol list ends above the alert band");
_Static_assert(LINK_PG_PORTS_MAX <= OUTBIND_LIST_ROWS,
               "the PROG PORT column is no taller than the protocols'");
_Static_assert(OUTBIND_PROTOS <= 2u * OUTBIND_LIST_ROWS,
               "the protocols take two columns of the list at most");

/**
 * @brief The board switch (outputs_node.h) in the grid and node views: the
 *        left column's width, 60px high, 8px above LAST WRITE at its
 *        highest; two segments side by side, 146px each.  In the board
 *        view: the foot of the IN USE column, 168px wide, the segments
 *        52px high, one over the other 4px apart.
 */
#define OU_SW_H   60
#define OU_SW_Y   (LAST_Y - 8 - OU_SW_H)  /**< Its top in the grid views. */
#define OU_SW_GAP 8                       /**< Between its segments, px. */
#define OB_SW_SEG 52                      /**< A segment in the board view. */
#define OB_SW_H   (2 * OB_SW_SEG + 4)     /**< The switch there, px. */
#define OB_SW_Y   (OU_FOOT - OB_SW_H)     /**< Its top there. */

_Static_assert(CLR_Y + CLR_H + 8 <= OU_SW_Y,
               "UNBIND ALL PINS ends above the board switch");
_Static_assert(REASON_Y + 2 * OU_LINE + 8 <= OU_SW_Y,
               "the reason's two lines end above the board switch");
_Static_assert(OU_SW_H >= UI_TAP_MIN && OB_SW_SEG >= UI_TAP_MIN,
               "a segment is a finger tall");
_Static_assert((COL_W - OU_SW_GAP) / 2 >= 14 * OU_CELL,
               "a segment holds 14 cells of the label face");
