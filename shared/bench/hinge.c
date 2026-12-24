/**
 * @file
 * @brief Deflection about a hinge from gravity.
 *
 * See hinge.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "hinge.h"

#include <math.h>

#define RAD2DEG 57.29577951308232f  /**< degrees per radian */

float hinge_wrap_deg(float deg)
{
    float w = fmodf(deg + 180.0f, 360.0f);
    if (w < 0.0f) {
        w += 360.0f;
    }
    /* fmodf of a value just under 0 plus 360 can round to 360. */
    if (w >= 360.0f) {
        w -= 360.0f;
    }
    return w - 180.0f;
}

float hinge_rel_deg(float deg, float zero)
{
    return hinge_wrap_deg(deg - zero);
}

int16_t hinge_cdeg(float deg)
{
    long c = lroundf(hinge_wrap_deg(deg) * 100.0f);
    /* 179.996° rounds to 18000, which is -180.00°. */
    if (c >= 18000L) {
        c -= 36000L;
    }
    return (int16_t)c;
}

uint16_t hinge_q_steps(float q)
{
    if (!(q > 0.0f)) {
        return 0u;
    }
    if (q >= 6.5535f) {
        return UINT16_MAX;
    }
    return (uint16_t)lroundf(q * 10000.0f);
}

hinge_grade_t hinge_grade(float q)
{
    if (!(q >= HINGE_Q_MIN_G)) {
        return HINGE_TOO_STEEP;
    }
    return q >= HINGE_Q_OK_G ? HINGE_GOOD : HINGE_STEEP;
}

void hinge_from_g(const float g[3], hinge_t *out)
{
    out->ang_x = hinge_wrap_deg(atan2f(g[1], g[2]) * RAD2DEG);
    out->ang_y = hinge_wrap_deg(atan2f(-g[0], g[2]) * RAD2DEG);
    out->qx = sqrtf(g[1] * g[1] + g[2] * g[2]);
    out->qy = sqrtf(g[0] * g[0] + g[2] * g[2]);
    out->steep_x = !(out->qx >= HINGE_Q_MIN_G);
    out->steep_y = !(out->qy >= HINGE_Q_MIN_G);
}

float hinge_angle(const hinge_t *h, hinge_axis_t axis)
{
    return axis == HINGE_AXIS_Y ? h->ang_y : h->ang_x;
}

float hinge_q(const hinge_t *h, hinge_axis_t axis)
{
    return axis == HINGE_AXIS_Y ? h->qy : h->qx;
}

bool hinge_mean(const float (*s)[3], size_t n, float out[3])
{
    if (s == NULL || out == NULL || n == 0u) {
        return false;
    }
    float sum[3] = {0.0f, 0.0f, 0.0f};
    for (size_t i = 0; i < n; ++i) {
        for (int a = 0; a < 3; ++a) {
            sum[a] += s[i][a];
        }
    }
    for (int a = 0; a < 3; ++a) {
        out[a] = sum[a] / (float)n;
    }
    return true;
}

bool hinge_frame(const float (*s)[3], size_t n, const acc_cal_t *cal,
                 hinge_t *out)
{
    float m[3];
    if (out == NULL || !hinge_mean(s, n, m)) {
        return false;
    }
    acc_cal_apply(cal, m, m);
    hinge_from_g(m, out);
    return true;
}

bool hinge_gravity(float ang_x, float ang_y, float g[3])
{
    const float r = 3.14159265f / 180.0f;
    const float sx = sinf(ang_x * r), cx = cosf(ang_x * r);
    const float sy = sinf(ang_y * r), cy = cosf(ang_y * r);
    /* gy / gz = tan X and -gx / gz = tan Y, times cos X cos Y; gz has the
     * sign both cosines have. */
    const float v[3] = { -sy * cx, sx * cy, cx * cy };
    const float n = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (!(n > 0.0f) || !(fabsf(v[2]) >= 0.05f * n)) {
        return false;
    }
    const float k = (cy < 0.0f) ? -1.0f / n : 1.0f / n;
    for (int i = 0; i < 3; ++i) {
        g[i] = v[i] * k;
    }
    return true;
}

/** @brief Degrees a radian. */
#define DEG (180.0f / 3.14159265f)

/**
 * @brief Gravity across a line in the board's plane, in that plane.
 * @param g       Gravity, g.
 * @param off_deg The line from X, °.
 * @return it, g.
 */
static float across(const float g[3], float off_deg)
{
    return g[1] * cosf(off_deg / DEG) - g[0] * sinf(off_deg / DEG);
}

/**
 * @brief The error of a mean's direction at 95%.
 * @param n How many readings.
 * @return it squared, g².
 */
static float noise2(unsigned n)
{
    const float e = 2.0f * HINGE_NOISE_G;
    return e * e / (float)(n > 0u ? n : 1u);
}

void hinge_line(const float from[3], unsigned from_n, const float to[3],
                unsigned to_n, hinge_line_t *out)
{
    const float dx = to[0] - from[0], dy = to[1] - from[1];
    const float n = sqrtf(dx * dx + dy * dy);
    *out = (hinge_line_t){ 0 };
    if (!(n >= HINGE_LINE_MIN_G)) {
        return;
    }
    float off = atan2f(dx, -dy) * DEG;      /* across the change */
    if (off < -45.0f) {
        off += 180.0f;
    } else if (off >= 135.0f) {
        off -= 180.0f;
    }
    const float ux = cosf(off / DEG), uy = sinf(off / DEG);
    const float along = fabsf(ux * (from[0] + to[0]) + uy * (from[1] + to[1]))
                        / 2.0f;
    const float at = atan2f(across(from, off), from[2]) * DEG;
    const float then = atan2f(across(to, off), to[2]) * DEG;
    const float chord = fabsf(at);
    out->known = true;
    out->off_deg = off;
    out->err_deg = atanf(sqrtf(noise2(from_n) + noise2(to_n)) / n) * DEG;
    out->up_deg = asinf(along < 1.0f ? along : 1.0f) * DEG;
    out->turn_deg = hinge_wrap_deg(then - at);
    out->chord_deg = chord > 90.0f ? 180.0f - chord : chord;
}

bool hinge_about(const float g[3], float off_deg, float *deg)
{
    const float a = across(g, off_deg);
    if (!(a * a + g[2] * g[2] >= HINGE_LINE_Q_MIN_G * HINGE_LINE_Q_MIN_G)) {
        return false;
    }
    *deg = atan2f(a, g[2]) * DEG;
    return true;
}

float hinge_line_miss(const hinge_line_t *h, float throw_deg)
{
    const float t = fabsf(throw_deg), err = h->err_deg / DEG;
    const float at = cosf(h->chord_deg / DEG);
    const float out = fabsf(cosf((h->chord_deg + t) / DEG) - at);
    const float back = fabsf(cosf((h->chord_deg - t) / DEG) - at);
    const float up = h->up_deg < 80.0f ? h->up_deg : 80.0f;
    return tanf(up / DEG) * (out > back ? out : back) * err * DEG
           + t * (1.0f - cosf(err));
}
