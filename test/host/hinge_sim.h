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
 * @brief Gravity in the node's frame.
 * @param up_deg     The hinge over level, °: 0 a wing's, 45 a V tail's, 90 a
 *                   fin's.
 * @param chord_deg  The surface turned about its hinge, from level, °: how the
 *                   plane stands and the throw.
 * @param turned_deg The node's X axis off the hinge line, °: 90 puts its Y axis
 *                   on it.
 * @param g          Receives it, 1g long.
 */
static inline void hinge_sim_g(float up_deg, float chord_deg, float turned_deg,
                               float g[3])
{
    const float r = 0.01745329252f;
    const float along = sinf(up_deg * r);
    const float across = cosf(up_deg * r) * sinf(chord_deg * r);
    const float s = sinf(turned_deg * r), c = cosf(turned_deg * r);
    g[0] = along * c + across * s;
    g[1] = across * c - along * s;
    g[2] = cosf(up_deg * r) * cosf(chord_deg * r);
}

/** @brief The state of the noise's xorshift generator, never 0. */
static uint32_t hinge_noise_state = 1u;

/** @brief The noise from its start again.  @param seed its start, not 0 */
static inline void hinge_noise_seed(uint32_t seed)
{
    hinge_noise_state = seed;
}

/** @brief The next number, evenly spread.  @return over 0, under 1 */
static inline float hinge_noise_even(void)
{
    uint32_t x = hinge_noise_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    hinge_noise_state = x;
    return ((float)(x >> 9) + 0.5f) / 8388608.0f;
}

/** @brief Noise of a normal distribution, 1 rms.  @return it */
static inline float hinge_noise(void)
{
    const float far = sqrtf(-2.0f * logf(hinge_noise_even()));
    return far * cosf(6.2831853f * hinge_noise_even());
}

/**
 * @brief The node's two angles as it sends them, in its 0.01° steps.
 * @param g   Gravity in its frame, g.
 * @param rms The noise of a reading, g rms on each axis.
 * @param deg Receives the angles about X and Y, °.
 * @return bit 0: X is too steep, bit 1: Y.
 */
static inline uint8_t hinge_sim_read(const float g[3], float rms, float deg[2])
{
    float m[3];
    for (int k = 0; k < 3; ++k) {
        m[k] = g[k] + (rms > 0.0f ? rms * hinge_noise() : 0.0f);
    }
    hinge_t h;
    hinge_from_g(m, &h);
    deg[0] = roundf(h.ang_x * 100.0f) / 100.0f;
    deg[1] = roundf(h.ang_y * 100.0f) / 100.0f;
    return (uint8_t)((h.steep_x ? 1u : 0u) | (h.steep_y ? 2u : 0u));
}

/** @brief hinge_sim_g() and hinge_sim_read() without noise.
 *  @param up_deg     as there  @param chord_deg as there
 *  @param turned_deg as there  @param deg       as there  @return as there */
static inline uint8_t hinge_sim(float up_deg, float chord_deg,
                                float turned_deg, float deg[2])
{
    float g[3];
    hinge_sim_g(up_deg, chord_deg, turned_deg, g);
    return hinge_sim_read(g, 0.0f, deg);
}
