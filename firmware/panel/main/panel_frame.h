/**
 * @file panel_frame.h
 * @brief panel_frame.c: the render loop.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "gfx.h"

/**
 * @brief The canvas the next frame is drawn on (display_canvas()), after
 *        what Screen rotation asks of the UI: a whole repaint when the
 *        canvas changed between a logical buffer and a frame buffer, and
 *        the band's alert when 180° fell back to NORMAL.  Every loop that
 *        renders takes its canvas here, on the task that flips
 *        (panel_frame.c).
 * @return the canvas
 */
gfx_canvas_t *panel_canvas(void);

/** @brief The render loop.  Does not return. */
void panel_frame_loop(void);
