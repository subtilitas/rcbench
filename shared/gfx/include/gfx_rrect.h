/**
 * @file
 * @brief The path of a rounded rectangle: its length, a point at a
 *        fraction of it, the fraction of a pixel, and an antialiased
 *        stroke along a span of it.  The rings of a rectangular display
 *        follow this path where a round display's follow a circle.
 *
 * The path is the stroke's center line: a rectangle from (x0, y0) to (x1,
 * y1) in pixel-edge coordinates (pixel (x, y) covers x to x + 1 and y to
 * y + 1, its center at x + 0.5, y + 0.5) with quarter circles of radius r
 * at its corners.  The fraction t runs from 0 at the top edge's center
 * clockwise to 1 at the same point, t 0.5 at the bottom edge's center; a t
 * outside 0 to 1 wraps.
 *
 * A stroke of width w paints each pixel whose center lies within w / 2 +
 * 0.5 of the path with coverage clamp(w / 2 + 0.5 - d, 0, 1) across and,
 * at the span's two ends, clamp(0.5 + s, 0, 1) along, s the pixel's
 * distance inside the span in pixels; the colour is blended onto what the
 * canvas holds.  Only the pixels of the stroke's band are visited: the
 * corners' are tested on their squared distance first, so a ring of a
 * 172 x 320 display costs about 4,000 pixel visits and 1,400 square roots.
 *
 * Pure C, float arithmetic, no heap.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A rounded rectangle's path. */
typedef struct {
    float x0; /**< the left edge, pixels */
    float y0; /**< the top edge */
    float x1; /**< the right edge */
    float y1; /**< the bottom edge */
    float r;  /**< the corners' radius, at most half the shorter side */
    float sx; /**< half the top straight: (x1 - x0) / 2 - r */
    float sy; /**< half the side straight: (y1 - y0) / 2 - r */
    float len; /**< the path's length */
} gfx_rrect_t;

/**
 * @brief Set a path up.
 * @param p  receives it
 * @param x0 the left edge
 * @param y0 the top edge
 * @param x1 the right edge, above x0
 * @param y1 the bottom edge, below y0
 * @param r  the corners' radius; cut to 0 to half the shorter side
 */
void gfx_rrect_make(gfx_rrect_t *p, float x0, float y0, float x1, float y1,
                    float r);

/**
 * @brief The path's length.
 * @param p the path
 * @return pixels
 */
float gfx_rrect_len(const gfx_rrect_t *p);

/**
 * @brief The point at a fraction of the path.
 * @param p the path
 * @param t the fraction, 0 at the top center, clockwise; wraps
 * @param x receives its column
 * @param y receives its row
 */
void gfx_rrect_point(const gfx_rrect_t *p, float t, float *x, float *y);

/**
 * @brief The fraction of the path's point nearest a point, and the
 *        distance to it.
 * @param p the path
 * @param x the point's column
 * @param y its row
 * @param d receives the distance, pixels; NULL is allowed
 * @return the fraction, 0 to below 1
 */
float gfx_rrect_t_of(const gfx_rrect_t *p, float x, float y, float *d);

/**
 * @brief Stroke a span of the path: from t0 clockwise to t1.  t1 below t0
 *        wraps past 12 o'clock; t1 - t0 of 1 or more is the whole path; t0
 *        equal to t1 draws nothing.
 * @param c     the canvas
 * @param p     the path
 * @param w     the stroke's width, pixels
 * @param t0    the span's start
 * @param t1    its end
 * @param color the colour
 */
void gfx_rrect_stroke(gfx_canvas_t *c, const gfx_rrect_t *p, float w,
                      float t0, float t1, gfx_color_t color);

/**
 * @brief Stroke @p n dashes evenly along the whole path, the first
 *        centered at 12 o'clock.
 * @param c     the canvas
 * @param p     the path
 * @param w     the stroke's width, pixels
 * @param n     the dashes, 1 or more
 * @param duty  each dash's share of its period, 0 to 1
 * @param color the colour
 */
void gfx_rrect_dashes(gfx_canvas_t *c, const gfx_rrect_t *p, float w, int n,
                      float duty, gfx_color_t color);

#ifdef __cplusplus
}
#endif
