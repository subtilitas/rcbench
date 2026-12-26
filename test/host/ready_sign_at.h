/**
 * @file ready_sign_at.h
 * @brief Whether a READY card shows a state's sign at a place: the sign of
 *        ready_sign.h drawn again on the ground found there, compared pixel
 *        by pixel.
 *
 * Used by:
 * - test_plane_batch_pages.c
 * - test_ready_sign.c
 * - test_servo_drive_ready.c
 * - test_servo_ready_line.c
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <string.h>

#include "gfx.h"
#include "../../shared/ui/servo_run/ready_sign.h"

/** @brief The side of the square compared, px. */
#define RSA_SIDE (2 * READY_SIGN_R + 3)

/**
 * @brief Whether the sign of @p st stands round (@p cx, @p cy) on @p c.
 * @param c  the canvas as the card drew it
 * @param cx the sign's center, px
 * @param cy the sign's center, px
 * @param st an rdy_state_t
 * @return true when every pixel round it is the sign's or the ground's
 */
static inline bool ready_sign_at(const gfx_canvas_t *c, int cx, int cy,
                                 uint8_t st)
{
    static gfx_color_t px[RSA_SIDE * RSA_SIDE];
    gfx_canvas_t want;
    const int half = RSA_SIDE / 2;
    const gfx_color_t ground = gfx_pixel_get(c, cx - half, cy - half);

    gfx_canvas_init(&want, px, RSA_SIDE, RSA_SIDE, RSA_SIDE);
    gfx_fill_rect(&want, 0, 0, RSA_SIDE, RSA_SIDE, ground);
    ready_sign_draw(&want, half, half, st);
    for (int y = 0; y < RSA_SIDE; ++y) {
        for (int x = 0; x < RSA_SIDE; ++x) {
            if (gfx_pixel_get(c, cx - half + x, cy - half + y)
                != gfx_pixel_get(&want, x, y)) {
                return false;
            }
        }
    }
    return true;
}
