/**
 * @file
 * @brief The drawing of a plane from above, nose up: its outline per type
 *        and where each position's servo, surface and label are.
 *
 * Every figure is in the drawing's own 640 x 420 units, a pixel each at full
 * size.  Outlines are lines of this file's tables, mirrored about x 320; no
 * picture is stored.  The left wing is on the left, as seen from behind.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "plane.h"

/** @brief The drawing's width, units. */
#define PLANE_ART_W 640
/** @brief Its height, units. */
#define PLANE_ART_H 420
/** @brief A servo's dot: its radius, px at every size of the drawing that
 *         takes taps. */
#define PLANE_ART_DOT 23
/** @brief The least radius of one in a small drawing, px. */
#define PLANE_ART_DOT_MIN 7
/** @brief The label's width at most, units: 13 cells of 10px. */
#define PLANE_ART_LABEL_W 130
/** @brief The label's height, units. */
#define PLANE_ART_LABEL_H 20

/** @brief Where a position is in the drawing. */
typedef struct {
    int16_t    x;        /**< the dot's center                           */
    int16_t    y;        /**< see x                                      */
    gfx_rect_t label;    /**< the label's box                            */
    uint8_t    align;    /**< a gfx_align_t for it                       */
    bool       surface;  /**< @c edge holds a surface                    */
    int16_t    edge[4];  /**< the surface's line: x0, y0, x1, y1         */
} plane_spot_t;

/**
 * @brief Where position @p key is.
 * @param p   The plane.
 * @param key The position.
 * @param out Receives it; left as it was when false.
 * @return false for a position the plane does not have.
 */
bool plane_art_spot(const plane_t *p, plane_key_t key, plane_spot_t *out);

/**
 * @brief The plane's outline and its surfaces, without dots and labels.
 * @param c      The canvas.
 * @param p      The plane.
 * @param box    Where the drawing goes: scaled to fit, centered.
 * @param chosen The position whose surface is drawn in the warning colour;
 *               PLANE_K_NONE for none.
 */
void plane_art_draw(gfx_canvas_t *c, const plane_t *p, gfx_rect_t box,
                    plane_key_t chosen);

/**
 * @brief A point of the drawing in the canvas.
 * @param box The drawing's box, as plane_art_draw() takes it.
 * @param x   Its x, units; receives the canvas' x.
 * @param y   Its y, units; receives the canvas' y.
 */
void plane_art_map(gfx_rect_t box, int *x, int *y);
