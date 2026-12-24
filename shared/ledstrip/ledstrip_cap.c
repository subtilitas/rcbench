/**
 * @file
 * @brief The strip's 0.80A current cap on the final bytes, integer only
 *        (ledstrip.h has the model and the figures).
 *
 * SPDX-License-Identifier: MIT
 */
#include "ledstrip.h"

#include <string.h>

/**
 * @brief The sum of a frame's 3n bytes.
 * @param grb the frame, 3 bytes an LED
 * @param n its LEDs
 * @return the sum
 */
static uint64_t byte_sum(const uint8_t *grb, size_t n)
{
    uint64_t s = 0;
    for (const uint8_t *p = grb, *end = grb + n * LS_BYTES_PER_LED; p < end;
         p += LS_BYTES_PER_LED) {
        s += (uint32_t)p[0] + p[1] + p[2];
    }
    return s;
}

uint32_t ls_estimate_ua(const uint8_t *grb, size_t n)
{
    const uint64_t s = byte_sum(grb, n);
    const uint64_t ua = (uint64_t)n * LS_I_Q_UA
                        + (s * LS_I_CH_UA + 254u) / 255u;
    return ua > UINT32_MAX ? UINT32_MAX : (uint32_t)ua;
}

int32_t ls_sum_max(size_t n)
{
    const uint64_t idle = (uint64_t)n * LS_I_Q_UA;
    if (idle >= LS_CAP_UA) {
        return -1;
    }
    return (int32_t)(((uint64_t)LS_CAP_UA - idle) * 255u / LS_I_CH_UA);
}

ls_cap_t ls_cap(uint8_t *grb, size_t n)
{
    const int32_t smax = ls_sum_max(n);
    if (smax < 0) {
        memset(grb, 0, n * LS_BYTES_PER_LED);
        return LS_CAP_OFF;
    }
    const uint64_t s = byte_sum(grb, n);
    if (s <= (uint64_t)smax) {
        return LS_CAP_PASS;
    }
    /* Each floored byte is at most b x smax / s; those sum to smax.  The
     * floor comes from one division a frame: m = floor(smax x 2^32 / s) is
     * within 1 of the true reciprocal, so (b x m) >> 32 is the floor or
     * one less (b < 2^8), and one comparison corrects it. */
    const uint64_t m = ((uint64_t)smax << 32) / s;
    for (uint8_t *p = grb, *end = grb + n * LS_BYTES_PER_LED; p < end; ++p) {
        const uint64_t b = *p;
        uint64_t q = (b * m) >> 32;
        if ((q + 1u) * s <= b * (uint64_t)smax) {
            ++q;
        }
        *p = (uint8_t)q;
    }
    return LS_CAP_SCALED;
}

/**
 * @brief The check: the estimate from the bytes; above the cap the frame
 *        is zeroed.
 * @param grb the bytes, 3 a LED
 * @param n   LEDs
 * @param est receives the estimate of the frame as it is afterwards, µA
 * @return true when the frame was within the cap
 */
static bool check(uint8_t *grb, size_t n, uint32_t *est)
{
    *est = ls_estimate_ua(grb, n);
    if (*est <= LS_CAP_UA) {
        return true;
    }
    memset(grb, 0, n * LS_BYTES_PER_LED);
    *est = ls_estimate_ua(grb, n);
    return false;
}

bool ls_check(uint8_t *grb, size_t n)
{
    uint32_t est;
    return check(grb, n, &est);
}

ls_cap_t ls_limit(uint8_t *grb, size_t n, uint32_t *est_ua)
{
    uint32_t est;
    ls_cap_t r = ls_cap(grb, n);
    /* An all-off frame of a strip whose idle current reaches the cap stays
     * LS_CAP_OFF: there is nothing left to refuse. */
    if (!check(grb, n, &est) && r != LS_CAP_OFF) {
        r = LS_CAP_REFUSED;
    }
    if (est_ua != NULL) {
        *est_ua = est;
    }
    return r;
}
