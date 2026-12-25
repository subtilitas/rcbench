/**
 * @file
 * @brief LAYOUT on the rbmod carrier: its connectors in the order of the
 *        bench case's bottom wall.  layout_screen.c draws every other board
 *        in its three columns.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LAYOUT_WALL_H
#define RCBENCH_LAYOUT_WALL_H

#include "gfx.h"
#include "out_bind.h"

/**
 * @brief Draws the carrier's LAYOUT: J2 then J1, positions 4 to 1, the +
 *        nets, the other connectors, the carrier's version and the bottom wall.
 * @param c the canvas, the body under the band, cleared
 * @param r the carrier's roles; nothing for NULL
 */
void layout_wall_draw(gfx_canvas_t *c, const outbind_roles_t *r);

#endif /* RCBENCH_LAYOUT_WALL_H */
