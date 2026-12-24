/**
 * @file hinge_sim.h
 * @brief A control surface with the angle node on it, as gravity sees it: any
 *        hinge, any stand of the surface and a node turned on it, through the
 *        node's own arithmetic (hinge.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <math.h>
#include <stdint.h>

#include "hinge.h"

/**
 * @brief The node's two angles.
 * @param up_deg     The hinge over level, °: 0 a wing's, 45 a V tail's, 90 a
 *                   fin's.
 * @param chord_deg  The surface turned about its hinge, from level, °: how the
 *                   plane stands and the throw.
 * @param turned_deg The node's X axis off the hinge line, °: 90 puts its Y axis
 *                   on it.
 * @param deg        Receives the angles about X and Y, °.
 * @return bit 0: X is too steep, bit 1: Y.
 */
static inline uint8_t hinge_sim(float up_deg, float chord_deg,
                                float turned_deg, float deg[2])
{
    const float r = 0.01745329252f;
    const float along = sinf(up_deg * r);
    const float across = cosf(up_deg * r) * sinf(chord_deg * r);
    const float s = sinf(turned_deg * r), c = cosf(turned_deg * r);
    const float g[3] = { along * c + across * s, across * c - along * s,
                         cosf(up_deg * r) * cosf(chord_deg * r) };
    hinge_t h;
    hinge_from_g(g, &h);
    deg[0] = h.ang_x;
    deg[1] = h.ang_y;
    return (uint8_t)((h.steep_x ? 1u : 0u) | (h.steep_y ? 2u : 0u));
}
