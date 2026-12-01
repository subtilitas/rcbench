/**
 * @file f5b_replay.c
 * @brief An F5B motor run as 20ms windows (f5b_replay.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "f5b_replay.h"

#include <stddef.h>
#include <string.h>

/** @brief A point of the run: ms from the throttle and its value. */
typedef struct {
    int32_t ms;   /**< ms from the throttle */
    int32_t val;  /**< mA or mV */
} pt_t;

/** @brief The current, mA. */
static const pt_t k_amps[] = {
    {     0,       0 }, {   101,    2200 }, {   151,   23200 },
    {   251,   62000 }, {   302,  100800 }, {   352,  177000 },
    {   402,  195700 }, {   452,  190200 }, {   553,  179200 },
    {   653,  165900 }, {   754,  154900 }, {   854,  150500 },
    {   955,  144500 }, {  1055,  136600 }, {  1156,  127800 },
    {  1256,  120700 }, {  1357,  115600 }, {  1457,  110800 },
    {  1548,  107500 }, {  1598,   65500 }, {  1648,    3800 },
    {  1698,  -11700 }, {  1749,  -21200 }, {  1799,  -24900 },
    {  1849,  -11700 }, {  1899,       0 }, {  2663,       0 },
};

/** @brief The bus voltage, mV. */
static const pt_t k_volts[] = {
    {     0,   40260 }, {   101,   40220 }, {   151,   39880 },
    {   201,   39190 }, {   251,   38340 }, {   302,   37240 },
    {   352,   34940 }, {   402,   34380 }, {   452,   34300 },
    {   553,   34420 }, {   754,   34540 }, {   854,   34500 },
    {   955,   34460 }, {  1055,   34520 }, {  1156,   34580 },
    {  1256,   34580 }, {  1357,   34660 }, {  1457,   34700 },
    {  1548,   34720 }, {  1598,   36900 }, {  1648,   38540 },
    {  1698,   39140 }, {  1749,   39700 }, {  1799,   39830 },
    {  1849,   39580 }, {  1899,   39260 }, {  1950,   39260 },
    {  2000,   39300 }, {  2663,   39420 },
};

/**
 * @brief A table's value at a time, linear between its points, in 1/1000
 *        of its unit.
 * @param p    The points.
 * @param n    Their count.
 * @param t_us µs from the throttle.
 * @return The value x 1000.
 */
static int64_t interp(const pt_t *p, size_t n, int64_t t_us)
{
    if (t_us <= (int64_t)p[0].ms * 1000) {
        return (int64_t)p[0].val * 1000;
    }
    for (size_t k = 1; k < n; ++k) {
        const int64_t t1 = (int64_t)p[k].ms * 1000;
        if (t_us <= t1) {
            const int64_t t0 = (int64_t)p[k - 1].ms * 1000;
            const int64_t v0 = (int64_t)p[k - 1].val * 1000;
            const int64_t v1 = (int64_t)p[k].val * 1000;
            return v0 + (v1 - v0) * (t_us - t0) / (t1 - t0);
        }
    }
    return (int64_t)p[n - 1].val * 1000;
}

int32_t f5b_ua(int64_t t_us)
{
    return (int32_t)interp(k_amps, sizeof k_amps / sizeof k_amps[0], t_us);
}

int32_t f5b_mv(int64_t t_us)
{
    return (int32_t)(interp(k_volts, sizeof k_volts / sizeof k_volts[0], t_us) / 1000);
}

void f5b_window(int64_t t_end_us, uint32_t t_node, rcnode_pwr_win_t *w)
{
    memset(w, 0, sizeof *w);
    w->hdr.type = RCNODE_T_PWR_WIN;
    w->hdr.t_node = t_node;
    int64_t i_sum = 0;
    int64_t v_sum = 0;
    int32_t i_max = INT32_MIN;
    int32_t v_min = INT32_MAX;
    for (int j = 0; j < F5B_SAMPLES; ++j) {
        const int64_t t = t_end_us - 20000 + 1130 * (int64_t)(j + 1);
        const int32_t i = f5b_ua(t);
        const int32_t v = f5b_mv(t);
        i_sum += i;
        v_sum += v;
        i_max = i > i_max ? i : i_max;
        v_min = v < v_min ? v : v_min;
    }
    w->n = F5B_SAMPLES;
    w->i_mean = (int32_t)(i_sum / F5B_SAMPLES);
    w->i_max = i_max;
    w->v_mean = rcnode_v_field((int32_t)(v_sum / F5B_SAMPLES) * 1000);
    w->v_min = rcnode_v_field(v_min * 1000);
}
