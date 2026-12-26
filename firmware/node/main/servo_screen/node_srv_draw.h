/**
 * @file node_srv_draw.h
 * @brief The servo node's screen drawn onto a gfx canvas: the model of
 *        node_srv_view.h and the traces.  Pure C, under the host suite
 *        (test_node_srv_view, tools/render_node.py).
 *
 * Colours as the mock-up's: the screen (3, 6, 10), the band (10, 20, 32),
 * cards and graph (11, 22, 34) with edges (29, 58, 79), text (242, 246,
 * 250), second texts (127, 147, 168); ARMED red (255, 45, 85), amber (255,
 * 200, 61).  Each output S1 to S9 has a trace colour of its own, the same
 * on its tile's bar and current.
 *
 * Drawing: the band when its texts or the hold's bar change, the graph
 * when its traces, its scale or its top line change, the tile area when a
 * tile's text changes; a render with the same model and traces draws
 * nothing.  A gfx_damage record attached to the canvas collects what was
 * written.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "node_srv_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The drawing's memory: a checksum of each part as drawn. */
typedef struct {
    bool     drawn;  /**< the frame holds a full draw */
    int8_t   view;   /**< the view drawn: -1 the overview, else the output */
    uint8_t  n;      /**< the active channels drawn */
    uint32_t band;   /**< the band's */
    uint32_t graph;  /**< the graph's */
    uint32_t tiles;  /**< the tile area's, or the channel view's body */
} nss_view_t;

/**
 * @brief Forget the frame: the next nss_render() draws all.
 * @param v The drawing's memory.
 */
void nss_view_init(nss_view_t *v);

/**
 * @brief The trace colour of an output.
 * @param k The output, 0 to 8.
 * @return The colour.
 */
gfx_color_t nss_trace_color(unsigned k);

/**
 * @brief Draw the parts of the screen that changed.
 * @param v The drawing's memory.
 * @param c The canvas, NSS_W x NSS_H.
 * @param m The model.
 * @param t The traces.
 * @return The parts drawn, 0 to 3.
 */
int nss_render(nss_view_t *v, gfx_canvas_t *c, const nss_model_t *m,
               const nss_trace_t *t);

#ifdef __cplusplus
}
#endif
