/**
 * @file
 * @brief The RECEIVER screen's lanes: the geometry, and the call that draws
 *        the sixteen channels' traces, bars and values.  Private to
 *        analyser_screen.c (the state and the touches) and analyser_lanes.c
 *        (the drawing).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "ui_footer.h"
#include "ui_layout.h"
#include "ui_text.h"
#include "ui_theme.h"

#define ANL_LCARD_Y 64                  /**< The left card's top, px. */
/** @brief The left card's width, px: 740 (the screen asserts it). */
#define ANL_LCARD_W (UI_PANEL_W - UI_MARGIN - 260 - 8 - UI_MARGIN)
/** @brief The lowest row a lane may reach: 8px above the cards' foot. */
#define ANL_TEXT_FLOOR (UI_FOOTER_FLOOR - 8)

/** @brief The channel names and labels, 10 x 20. */
#define AN_FONT_LABEL (&gfx_font_10x20)
#define AN_FONT_FINE  UI_FONT_FINE       /**< The values and bytes, 8 x 16. */

/*
 * Sixteen lanes of recent history, one per channel.
 *
 * A lane keeps the last 200 samples, so the channel that moved is the one
 * with a step in its trace.  A glitch is a spike in one lane; a dropout is a
 * mark across all sixteen at the same instant: the silence puts one HIST_GAP
 * sample into every lane, drawn as a line over the trough's height with the
 * trace broken on both sides.
 *
 * A lane is history, then the current value: the trace answers which
 * channel moved, the bar answers how far it is from neutral.
 */
/** @brief Samples a lane keeps: one pixel a sample, about 2.8s of S.BUS
 *         frames 14ms apart. */
#define HIST      200
#define PITCH     1                  /**< Pixels a sample. */
/** @brief A sample that is no position: the receiver fell silent here. */
#define HIST_GAP  INT16_MIN

/* Eight rows of two. */
#define COLS      2                  /**< Lane columns. */
#define ROWS      8                  /**< Lanes a column. */
#define COL_W     ((ANL_LCARD_W - 16) / COLS)  /**< A column's pitch: 362px. */
#define LANE_H    38                 /**< A lane's height, px. */
#define LANE_TOP  (ANL_LCARD_Y + 8)      /**< The first lane's top: y 72. */

#define LAB_W     48   /**< The channel's name, CH01 at 10 x 20, and a gap. */
#define TRACE_W   (HIST * PITCH)     /**< The trace: 200px. */
#define BAR_GAP   8                  /**< Between the trace and the bar. */
#define BAR_W     56                 /**< The bar, px. */
#define VAL_GAP   6                  /**< Between the bar and the value. */
#define VAL_W     32                 /**< The value: 4 cells of 8 x 16. */
/** @brief A lane's width from its column's left edge: 350px. */
#define LANE_W    (LAB_W + TRACE_W + BAR_GAP + BAR_W + VAL_GAP + VAL_W)

_Static_assert(LANE_W + 12 <= COL_W, "a lane leaves 12px to the next column");
_Static_assert(LANE_TOP + ROWS * LANE_H <= ANL_TEXT_FLOOR,
               "the last lane ends above the cards' foot");

/** @brief What the lanes draw: the newest frame and the history of each channel. */
typedef struct {
    const int16_t (*hist)[HIST];  /**< the rings, 16 channels of HIST samples */
    unsigned       head;          /**< where the next sample goes */
    unsigned       filled;        /**< how many samples are valid */
    const uint16_t *us;           /**< the newest frame's channels, us */
    const uint16_t *raw;          /**< the bus's own values of them */
    bool           show_raw;      /**< draw raw under the pulse: S.BUS */
    unsigned       n;             /**< how many channels the frame has */
    bool           have;          /**< a frame was decoded */
    bool           silent;        /**< the receiver is silent */
    bool           failsafe;      /**< the newest frame carries the failsafe flag */
} analyser_lanes_t;

/**
 * @brief A channel's position in a frame, in tenths of a percent of travel.
 * @param us The channel's pulse width, us.
 * @return -1000 to 1000.
 */
int16_t analyser_lanes_position(uint16_t us);

/**
 * @brief The sixteen lanes: columns of eight, top down.
 * @param c       The canvas.
 * @param l       What they show.
 * @param covered A rectangle drawn over them (an open list), or NULL: a lane
 *                it touches is not drawn.
 */
void analyser_lanes_draw(gfx_canvas_t *c, const analyser_lanes_t *l,
                         const gfx_rect_t *covered);
