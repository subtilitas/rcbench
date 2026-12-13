/**
 * @file outputs_grid_int.h
 * @brief What the grid view's two halves share: outputs_screen.c (state,
 *        geometry, touch) and outputs_grid_draw.c (reasons, cells, drawing).
 *        Private to those two files.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"

#include "out_bind_take.h"
#include "outputs_screen.h"
#include "outputs_screen_int.h"
#include "ui_widgets.h"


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

_Static_assert(POP_Y + (int)OUTBIND_PROTOS * POP_ROW + 8 + 4 <= OU_FOOT,
               "the protocol list ends above the alert band");
_Static_assert(LINK_PG_PORTS_MAX <= OUTBIND_PROTOS,
               "the PROG PORT column is no taller than the protocols'");

enum { HIT_NONE = 0, HIT_DD, HIT_POP, HIT_CELL, HIT_CLEAR };


/** @brief The grid view's state. */
typedef struct {
    outbind_t bind;  /**< the binding shown */
    /** @brief The last binding a read confirmed: what the screen goes back to when
     * a read fails after an edit. */
    outbind_t confirmed;
    bind_read_t read;       /**< what the last reading was */
    /** @brief OFF was picked in the list, and is kept across readings until another
     * entry is picked or the screen is left. */
    bool      off_picked;
    bool      open;  /**< the protocol list is open */
    int       hit_kind;  /**< what the press is on, HIT_* */
    int       hit_index;  /**< the cell or the list row pressed */
    ui_hold_t clear;        /**< the hold on UNBIND ALL PINS */
    /** @brief The pin whose tap a PWM clash refused last, or -1: the line under the
     * protocol says why, until another pick or tick. */
    int       refused;
    outputs_result_t result;  /**< what became of the last write */

    outputs_apply_fn apply;  /**< the function that writes a binding */

    /** @brief The pins SENSORS and PD MINI held at the last frame. */
    uint64_t  iface[OUTPUTS_IFACE_COUNT];

    bool      chrome_valid[MAX_FBS];  /**< the chrome is drawn, per frame buffer */
    uint32_t  drawn_gen;  /**< gen as last drawn */
    uint32_t  gen;          /**< bumped by anything that changes the picture */
    bool      board_view;   /**< the board view is drawn, not this grid
                                 (outputs_view.c) */
} ou_grid_t;

/** @brief The grid view's state, one for the screen. */
extern ou_grid_t ou_s;
/** @brief The two files name the state as the one file did. */
#define s ou_s

/** @brief Marks the picture changed. */
void ou_touched(void);
/**
 * @brief Whether a programming port has pin @p index and no protocol does.
 * @param index the catalogue entry
 * @return true when a port holds it
 */
bool ou_prog_taken(uint8_t index);
/**
 * @brief What SENSORS or PD MINI holds pin @p index for.
 * @param index the catalogue entry
 * @return the function, or OUTPUTS_IFACE_NONE
 */
outputs_iface_t ou_iface_taken(uint8_t index);
/** @brief The pin of the PROG PORT entry shown, or OUTPUTS_NO_PIN.
 *  @return the pin */
uint8_t ou_shown_port_pin(void);
/**
 * @brief Whether the IOmcu would refuse pin @p index to the protocol edited.
 * @param index the catalogue entry
 * @return true for a PWM clash
 */
bool ou_clashes(uint8_t index);
/** @brief The protocol list's face.  @return its rect */
gfx_rect_t ou_dd_rect(void);
/** @brief The open list.  @return its rect */
gfx_rect_t ou_pop_rect(void);
/** @brief Row @p i of the open list.  @param i the row  @return its rect */
gfx_rect_t ou_pop_row_rect(int i);
/** @brief UNBIND ALL PINS' key.  @return its rect */
gfx_rect_t ou_clear_rect(void);
/** @brief Whether UNBIND ALL PINS is offered.  @return true when it is */
bool ou_clear_offered(void);
/** @brief Cell @p i's rect.  @param i the catalogue entry  @return its rect */
gfx_rect_t ou_cell_rect(int i);
/**
 * @brief What stands beside the grid's binding for a move (pin_take.h).
 * @param ctx takes it; its arrays hold until the next call
 */
void ou_take_ctx(outbind_take_ctx_t *ctx);
/** @brief The protocol selected, within the table.  @return its entry */
const outbind_proto_t *ou_chosen_proto(void);
/**
 * @brief Draws the grid view.
 * @param c the canvas
 * @param buffer_index the frame buffer
 */
void ou_render(gfx_canvas_t *c, int buffer_index);
