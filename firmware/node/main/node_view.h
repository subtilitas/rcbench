/**
 * @file node_view.h
 * @brief The display node's 320 x 240 screen without hardware: the
 *        touch's tap, the layout and the drawing onto a gfx canvas of the
 *        values node_vmodel.h keeps.  Pure C, under the host suite
 *        (test_node_view, tools/render_node.py).
 *
 * The screen is 320 x 240, landscape.  A band of 30px at the top names the
 * link and, when no value comes, the sensor; under it three rows of 52px,
 * voltage, current and power.  Each row holds the live value in 32x44
 * digits on the left and its highest (an up triangle) and lowest (a down
 * triangle) in 10x20 text right of NV_SPLIT_X.  The foot row holds one
 * button, RESET, of 96 x 48px at x 216, y 188 (slot 2 of node_ui.h's
 * foot row).
 *
 * Values (node_vmodel.h): the live value is the mean of the windows since
 * the last frame (NV_FRAME_MS, 5 frames a second); the highest and lowest
 * are those of the single windows since the start or the last reset.
 *
 * Touch: a tap on RESET resets all six.  Nothing else is a touch
 * function: no hold, no swipe, no tap elsewhere.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "node_vmodel.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The screen and its parts, px. @{ */
#define NV_W        320  /**< width */
#define NV_H        240  /**< height */
#define NV_BAND_H    30  /**< the band at the top */
#define NV_ROW_H     52  /**< one value's row */
#define NV_SPLIT_X  220  /**< the live value left, its highest and lowest right */
#define NV_VAL_RIGHT 196 /**< the live value's digits end here */
#define NV_EXT_TEXT_X 244 /**< the highest's and lowest's text starts here */
#define NV_BAND_SPLIT 110 /**< the band's left text ends, its right text starts */
#define NV_BAND_PAD    6  /**< the band's texts from its ends */
/** @} */

/** @brief Timing, ms. @{ */
#define NV_FRAME_MS  200u  /**< a frame: 5 a second */
#define NV_UP_MS      60u  /**< no touch this long is the release */
/** @} */

/** @brief What the screen shows. */
typedef struct {
    uint8_t    lang;     /**< RCNODE_LANG_*; English unless linked */
    bool       linked;   /**< a central is connected and subscribed */
    nv_frame_t f;        /**< the values */
} nv_model_t;

/** @brief The drawing's memory: what each part shows now. */
typedef struct {
    bool     drawn;              /**< the frame holds a full draw */
    char     left[24];           /**< the band's link text */
    char     right[24];          /**< the band's right text */
    char     reset[12];          /**< RESET's label */
    char     val[NV_Q_N][12];    /**< each live value */
    char     hi[NV_Q_N][12];     /**< each highest */
    char     lo[NV_Q_N][12];     /**< each lowest */
} nv_view_t;

/** @brief The touch's memory. */
typedef struct {
    bool     down;    /**< a press runs */
    uint32_t t_down;  /**< when it started */
    uint32_t t_seen;  /**< when a touch was last read */
    int16_t  x;       /**< where it started, screen px */
    int16_t  y;       /**< where it started, screen px */
} nv_touch_t;

/** @brief What a touch step gives. */
typedef enum {
    NV_TOUCH_NONE = 0,  /**< nothing */
    NV_TOUCH_TAP,       /**< a tap at nv_touch_t's x, y */
} nv_touch_ev_t;

/**
 * @brief One look at the touch controller, every 20ms or so.
 * @param t      The touch; NULL gives nothing.
 * @param down   A finger is on the screen.
 * @param x      Where, screen px (nv_touch_map()).
 * @param y      Where, screen px.
 * @param now_ms The clock; wraps are handled.
 * @return NV_TOUCH_TAP when a press ends, NV_UP_MS after the last touch,
 *         at the point it began; NV_TOUCH_NONE otherwise.
 */
nv_touch_ev_t nv_touch_step(nv_touch_t *t, bool down, int x, int y,
                            uint32_t now_ms);

/**
 * @brief RESET's box.
 * @return The box, 96 x 48px at x 216, y 188.
 */
gfx_rect_t nv_reset_rect(void);

/**
 * @brief Whether a point is on RESET.
 * @param x Screen px.
 * @param y Screen px.
 * @return true on the button; false elsewhere, in the rows and the band.
 */
bool nv_hit_reset(int x, int y);

/**
 * @brief The touch controller's point on the screen.  The FT6336G reports
 *        the panel's portrait frame, x 0 to 239 and y 0 to 319; the screen
 *        is that frame turned for landscape.  The turn's direction is
 *        unconfirmed on the board (docs/Nodes.md, "The display node").
 * @param tx The controller's x.
 * @param ty The controller's y.
 * @param sx Receives the screen's x, 0 to NV_W - 1.
 * @param sy Receives the screen's y, 0 to NV_H - 1.
 */
void nv_touch_map(int tx, int ty, int *sx, int *sy);

/**
 * @brief The texts' words in @p lang.
 * @param lang   RCNODE_LANG_*; another value is English.
 * @param linked The link stands.
 * @return The band's left text: "STANDALONE" without a link, whatever the
 *         language; "CONNECTED" or "VERBUNDEN" with one.
 */
const char *nv_text_link(uint8_t lang, bool linked);

/**
 * @brief RESET's label.
 * @param lang   RCNODE_LANG_*; another value is English.
 * @param linked The link stands.
 * @return "RESET"; "LÖSCHEN" with a link and LANG German.
 */
const char *nv_text_reset(uint8_t lang, bool linked);

/**
 * @brief The band's right text.
 * @param m The model.
 * @return Without values "NO SENSOR" or "KEIN SENSOR"; else "".
 */
const char *nv_text_right(const nv_model_t *m);

/**
 * @brief Forget what the frame holds: the next nv_render() draws all.
 * @param v The drawing's memory; NULL does nothing.
 */
void nv_view_init(nv_view_t *v);

/**
 * @brief Draw the parts of @p m that changed since the last call; all of
 *        it after nv_view_init().  A gfx_damage record attached to the
 *        canvas collects the rectangles written.
 * @param v The drawing's memory.
 * @param c The canvas, NV_W x NV_H.
 * @param m The model.
 * @return The parts drawn; 0 when nothing changed or an argument is NULL.
 */
int nv_render(nv_view_t *v, gfx_canvas_t *c, const nv_model_t *m);

#ifdef __cplusplus
}
#endif
