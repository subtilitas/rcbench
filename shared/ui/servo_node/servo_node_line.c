/**
 * @file
 * @brief The angle about a hinge line, see servo_node_line.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_node_line.h"

#include <math.h>
#include <string.h>

#include "hinge.h"

/** @brief The longest still time told, ms. */
#define STILL_MAX_MS 60000u

void servo_line_reading(servo_node_line_t *l, const servo_test_enc_t *e)
{
    l->now   = e->grav;
    l->at_ms = e->taken_ms;
    if (l->now.state != (uint8_t)SERVO_GRAV_OK) {
        l->n = 0u;
        return;
    }
    const float *g = l->now.g;
    const float d[3] = { g[0] - l->ref[0], g[1] - l->ref[1],
                         g[2] - l->ref[2] };
    if (l->n == 0u || e->gap
        || d[0] * d[0] + d[1] * d[1] + d[2] * d[2]
               > SERVO_LINE_STILL_G * SERVO_LINE_STILL_G) {
        memcpy(l->ref, g, sizeof(l->ref));
        l->from_ms = e->taken_ms;
        l->n = 0u;
        l->put = 0u;
    }
    memcpy(l->last[l->put], g, sizeof(l->last[0]));
    l->put = (uint8_t)((l->put + 1u) % SERVO_LINE_MEAN);
    l->n = (uint8_t)(l->n < SERVO_LINE_MEAN ? l->n + 1u : SERVO_LINE_MEAN);
}

uint16_t servo_line_still_ms(const servo_node_line_t *l)
{
    if (l->n == 0u) {
        return 0u;
    }
    const uint32_t ms = l->at_ms - l->from_ms;
    return (uint16_t)(ms < STILL_MAX_MS ? ms : STILL_MAX_MS);
}

servo_grav_t servo_line_mean(const servo_node_line_t *l)
{
    servo_grav_t m = l->now;
    if (l->n == 0u) {
        return m;
    }
    for (unsigned k = 0u; k < 3u; ++k) {
        float sum = 0.0f;
        for (unsigned i = 0u; i < l->n; ++i) {
            sum += l->last[i][k];
        }
        m.g[k] = sum / (float)l->n;
    }
    m.n = (uint8_t)(l->n * SERVO_LINE_MEAN_N / SERVO_LINE_MEAN);
    m.n = m.n > 0u ? m.n : 1u;
    return m;
}

bool servo_line_set(servo_node_line_t *l, float off_deg, const float zero[3],
                    bool neg)
{
    float at = 0.0f;
    if (!hinge_about(zero, off_deg, &at)) {
        return false;
    }
    l->on       = true;
    l->neg      = neg;
    l->off_deg  = off_deg;
    l->zero_deg = at;
    ++l->gen;
    return true;
}

void servo_line_clear(servo_node_line_t *l)
{
    if (l->on) {
        l->on = false;
        ++l->gen;
    }
}

void servo_line_enc(const servo_node_line_t *l, const servo_test_enc_t *e,
                    servo_test_enc_t *out)
{
    float at = 0.0f;
    servo_angle_in_t in = { .taken_ms = e->taken_ms, .gap = e->gap,
                            .grav = e->grav };
    const servo_grav_t g = servo_line_mean(l);
    in.valid = g.state == (uint8_t)SERVO_GRAV_OK
               && hinge_about(g.g, l->off_deg, &at);
    if (in.valid) {
        at = hinge_wrap_deg(at - l->zero_deg);
        in.deg = l->neg ? -at : at;
        in.still_ms = servo_line_still_ms(l);
    }
    (void)servo_angle_enc(&in, out);
}
