/**
 * @file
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
#include "ui_press.h"
#include "ui_text.h"

#include "out_bind_take.h"
#include "outputs_screen.h"
#include "outputs_screen_int.h"
#include "ui_widgets.h"

#include "outputs_grid_layout.h"

enum {
    HIT_NONE = UI_PRESS_NONE, /**< no press */
    HIT_DD, /**< the protocol drop-down */
    HIT_POP, /**< a row of the protocol list */
    HIT_CELL, /**< a pin's cell */
    HIT_CLEAR /**< the hold on UNBIND ALL PINS */
};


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
    ui_press_t press;  /**< the press, on a HIT_* */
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
/** @brief Whether UNBIND ALL PINS is offered.
 *  @return true when UNBIND ALL PINS is offered */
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
