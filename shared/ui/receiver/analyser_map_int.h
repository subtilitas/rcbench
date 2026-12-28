/**
 * @file
 * @brief RECEIVER's MAPPING tab: every servo PWM output with the receiver channel
 *        it follows; a tap on one opens the receiver list (rx_pick.h).
 *        Private to analyser_screen.c.
 *
 * The outputs are those of the binding the OUTPUTS screen has read, so the
 * tab shows the same ones on every board, whichever view OUTPUTS has.  The
 * list stands inside the card above the supplies: it covers no OFF.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "analyser_raw_int.h"
#include "gfx.h"
#include "rx_pass_map.h"
#include "touch_types.h"

#define ANM_X      (UI_MARGIN + 8)      /**< The faces' left edge, px. */
#define ANM_HEAD_Y (ANL_LCARD_Y + 12)   /**< The heading's top: y 76. */
#define ANM_Y      (ANM_HEAD_Y + 32)    /**< The first face's top: y 108. */
#define ANM_COLS   2                    /**< Faces side by side. */
#define ANM_GAP    12                   /**< Between two rows, px. */
/** @brief Between the two columns, px: the list over one ends left or right
 *         of the other's faces. */
#define ANM_COL_GAP 28
/** @brief A face's width: 348px. */
#define ANM_W      ((ANL_LCARD_W - 16 - ANM_COL_GAP) / ANM_COLS)
#define ANM_H      UI_TAP_MIN           /**< A face's height: 48px. */
/** @brief The faces' rows: 8 outputs in 2 columns. */
#define ANM_ROWS   (((int)RXP_UI_CHANNELS + ANM_COLS - 1) / ANM_COLS)
/** @brief The hint under the faces: y 346. */
#define ANM_HINT_Y (ANM_Y + ANM_ROWS * (ANM_H + ANM_GAP) - 2)
/** @brief OPEN OUTPUTS, while no output is a servo's PWM: its top, y 140. */
#define ANM_OPEN_Y (ANM_Y + 32)
#define ANM_OPEN_W 240                  /**< Its width, px. */
_Static_assert(ANM_HINT_Y + 20 <= ANR_P5_Y, "the hint ends above the supplies");

/** @brief The tab's state cleared, the list closed. */
void analyser_map_reset(void);

/** @brief RECEIVER is left: the press drops and the list closes. */
void analyser_map_leave(void);

/** @brief Touch events were lost: a press on a face or a row drops. */
void analyser_map_cancel(void);

/**
 * @brief Time passed: the list's guard, and the list closed once its output
 *        is no servo PWM any more.
 * @param dt_s The frame's time, s.
 * @return true when what the tab draws has changed, the port, the bus and the
 *         scale in the settings among it.
 */
bool analyser_map_tick(float dt_s);

/**
 * @brief An event while the list is open, or a press on the box it left less
 *        than RX_PICK_GUARD_MS ago.
 * @param evt The event.
 * @return true when it is spent.
 */
bool analyser_map_list_event(const touch_event_t *evt);

/**
 * @brief A press at a point: on a face or on OPEN OUTPUTS it begins there.
 * @param x The press, px, in the screen's coordinates.
 * @param y The press, px.
 * @return true when it landed on one.
 */
bool analyser_map_press(int x, int y);

/** @brief Why PASS-THROUGH ON would drive no output. */
typedef enum {
    ANM_GAP_NONE = 0, /**< an output is mapped                           */
    ANM_GAP_EMPTY,    /**< the outputs are read, and none has a channel  */
    ANM_GAP_UNREAD,   /**< the outputs are not read from the IOmcu       */
    ANM_GAP_ODD       /**< the IOmcu answers with pages that describe no
                           binding: the pins are to be set anew          */
} anm_gap_t;

/**
 * @brief Whether an output of the binding read has a receiver channel.
 * @return ANM_GAP_NONE when one has, else what is missing
 */
anm_gap_t analyser_map_gap(void);

/**
 * @brief The lift of the contact analyser_map_press() took: a tap on the face
 *        it began on opens the list, a tap on OPEN OUTPUTS the OUTPUTS
 *        screen on SERVO PWM, whose home tag returns to RECEIVER.
 * @param evt The event, TOUCH_EVENT_UP.
 */
void analyser_map_lift(const touch_event_t *evt);

/**
 * @brief The outputs the tab shows.
 * @return How many, 0 to RXP_UI_CHANNELS.
 */
unsigned analyser_map_count(void);

/**
 * @brief Face @p i.
 * @param i 0 for the first, in the order of the bank channels.
 * @return Its rectangle; empty past the last.
 */
gfx_rect_t analyser_map_face(unsigned i);

/**
 * @brief The button OPEN OUTPUTS.
 * @return Its rectangle; empty while an output has a face, and before the
 *         first read; there while the pages read describe no binding.
 */
gfx_rect_t analyser_map_open_rect(void);

/**
 * @brief The text of face @p i: `GPIO 5 <- CH3 REV`, or `GPIO 5 <-
 *        NONE`.
 * @param i   The face.
 * @param buf Takes it; empty past the last.
 * @param n   Its size, bytes.
 */
void analyser_map_text(unsigned i, char *buf, size_t n);

/**
 * @brief Draws the tab without the list.  What an open list reaches is not
 *        drawn, as the lanes under one are not.
 * @param c       The canvas.
 * @param covered The open bus or port list's box, or NULL.
 */
void analyser_map_draw(gfx_canvas_t *c, const gfx_rect_t *covered);

/**
 * @brief Draws the open list, over the tab.
 * @param c The canvas.
 */
void analyser_map_draw_list(gfx_canvas_t *c);
