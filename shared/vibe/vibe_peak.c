/**
 * @file
 * @brief The rotor's 1x frequency found in the vibration (vibe_peak.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "vibe_peak.h"

#include <string.h>

#include "vibe_demod.h"

void vibe_peak_init(vibe_peak_t *pk)
{
    for (uint32_t k = 0; k < VIBE_PEAK_N / 2u; ++k) {
        int32_t c = 0;
        int32_t s = 0;
        vibe_cossin(k << (32u - VIBE_PEAK_LOG2), &c, &s);
        /* 2^30 to Q15, rounded; cos 0 = 1 is held to 32,767. */
        int32_t cq = (c + (1 << 14)) >> 15;
        int32_t sq = (s + (1 << 14)) >> 15;
        pk->cosq[k] = (int16_t)(cq > 32767 ? 32767 : cq);
        pk->sinq[k] = (int16_t)(sq > 32767 ? 32767 : sq);
    }
}

/**
 * @brief The Hann window at sample @p n, Q15.
 *
 * @param pk  The finder (its cosine table).
 * @param n   0 to VIBE_PEAK_N - 1.
 * @return    (1 - cos(2 pi n / N)) / 2, Q15.
 */
static int32_t hann(const vibe_peak_t *pk, uint32_t n)
{
    const uint32_t m = (n <= VIBE_PEAK_N / 2u) ? n : VIBE_PEAK_N - n;
    const int32_t c = (m == VIBE_PEAK_N / 2u) ? -32768 : pk->cosq[m];
    return (32768 - c) / 2;
}

/**
 * @brief The in-place radix-2 transform of re and im.
 *
 * @param pk  The finder.
 */
static void fft(vibe_peak_t *pk)
{
    /* Bit reversal. */
    for (uint32_t i = 1, j = 0; i < VIBE_PEAK_N; ++i) {
        uint32_t bit = VIBE_PEAK_N >> 1;
        for (; (j & bit) != 0u; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            const int32_t tr = pk->re[i];
            const int32_t ti = pk->im[i];
            pk->re[i] = pk->re[j];
            pk->im[i] = pk->im[j];
            pk->re[j] = tr;
            pk->im[j] = ti;
        }
    }
    for (uint32_t len = 2; len <= VIBE_PEAK_N; len <<= 1) {
        const uint32_t step = VIBE_PEAK_N / len;
        for (uint32_t i = 0; i < VIBE_PEAK_N; i += len) {
            for (uint32_t k = 0; k < len / 2u; ++k) {
                /* w = exp(-2 pi i k / len). */
                const size_t tw = (size_t)k * step;
                const int64_t wc = pk->cosq[tw];
                const int64_t ws = -(int64_t)pk->sinq[tw];
                const uint32_t a = i + k;
                const uint32_t b = a + len / 2u;
                const int64_t br = pk->re[b];
                const int64_t bi = pk->im[b];
                const int32_t tr = (int32_t)((br * wc - bi * ws + (1 << 14)) >> 15);
                const int32_t ti = (int32_t)((br * ws + bi * wc + (1 << 14)) >> 15);
                pk->re[b] = pk->re[a] - tr;
                pk->im[b] = pk->im[a] - ti;
                pk->re[a] += tr;
                pk->im[a] += ti;
            }
        }
    }
}

/**
 * @brief The k-th smallest of n values, by quickselect (reorders v).
 *
 * @param v  The values.
 * @param n  How many, > 0.
 * @param k  0 to n - 1.
 * @return   The k-th smallest.
 */
static uint64_t select_kth(uint64_t *v, uint32_t n, uint32_t k)
{
    uint32_t lo = 0;
    uint32_t hi = n - 1u;
    while (lo < hi) {
        /* Lomuto's partition around the middle value. */
        const uint32_t mid = lo + (hi - lo) / 2u;
        const uint64_t piv = v[mid];
        v[mid] = v[hi];
        v[hi] = piv;
        uint32_t store = lo;
        for (uint32_t i = lo; i < hi; ++i) {
            if (v[i] < piv) {
                const uint64_t t = v[i];
                v[i] = v[store];
                v[store] = t;
                ++store;
            }
        }
        v[hi] = v[store];
        v[store] = piv;
        if (k == store) {
            return v[k];
        }
        if (k < store) {
            hi = store - 1u;
        } else {
            lo = store + 1u;
        }
    }
    return v[k];
}

/**
 * @brief The strongest of the three bins around @p j; 0 at bin 0 and
 *        from N/2 on.
 *
 * @param pk  The finder.
 * @param j   The middle bin.
 * @return    The power.
 */
static uint64_t near3(const vibe_peak_t *pk, uint32_t j)
{
    if (j < 1u || j >= VIBE_PEAK_N / 2u) {
        return 0u;
    }
    uint64_t m = pk->p[j - 1u];
    m = pk->p[j] > m ? pk->p[j] : m;
    return pk->p[j + 1u] > m ? pk->p[j + 1u] : m;
}

/**
 * @brief Where the peak in bin @p k lies between bins: Hann's two-bin
 *        formula on the magnitudes of k - 1, k and k + 1.
 *
 * @param pk  The finder, its powers formed.
 * @param k   The bin, 1 to N/2 - 1.
 * @return    The position, bins x 65,536.
 */
static int64_t pos_q16(const vibe_peak_t *pk, uint32_t k)
{
    const int64_t a = vibe_isqrt64(pk->p[k - 1u]);
    const int64_t b = vibe_isqrt64(pk->p[k]);
    const int64_t c = vibe_isqrt64(pk->p[k + 1u]);
    int64_t d_q16 = 0;
    if (c > a && b + c > 0) {
        d_q16 = ((2 * c - b) * 65536) / (b + c);
    } else if (a + b > 0) {
        d_q16 = -((2 * a - b) * 65536) / (a + b);
    }
    d_q16 = d_q16 > 32768 ? 32768 : (d_q16 < -32768 ? -32768 : d_q16);
    return ((int64_t)k << 16) + d_q16;
}

/**
 * @brief The bin where harmonic @p h of a peak at @p pos (bins x 65,536)
 *        shows in the sampled spectrum: placed from the peak's position
 *        between bins, so its error is not multiplied by @p h, and folded
 *        at half the rate.  Nothing ahead of the samples stops a harmonic
 *        above fs/2 (the ADXL345's bandwidth is fs/2): one above it shows
 *        at fs - f, mod fs.
 *
 * @param pos  The peak's position, bins x 65,536, >= 0.
 * @param h    The harmonic.
 * @return     The bin, 0 to N/2.
 */
static uint32_t harm_bin(int64_t pos, uint32_t h)
{
    uint64_t j = (uint64_t)((pos * h + 32768) >> 16) % VIBE_PEAK_N;
    if (j > VIBE_PEAK_N / 2u) {
        j = VIBE_PEAK_N - j;
    }
    return (uint32_t)j;
}

/**
 * @brief Whether the three bins around @p j and around @p k share a bin.
 *
 * @param j  A bin.
 * @param k  The other bin.
 * @return   true when they lie 2 bins or less apart.
 */
static bool overlaps(uint32_t j, uint32_t k)
{
    return (j > k ? j - k : k - j) <= 2u;
}

/**
 * @brief A candidate's score: its own power, plus the strongest of the
 *        three bins around its 2x and, for 3 blades or more, around its
 *        blade-pass.  A harmonic whose bins share one with the candidate's
 *        or with the 2x's counts nothing: a folded harmonic lands on any
 *        bin, and a line counted twice would outscore the 1x.
 *
 * @param pk      The finder, its powers formed.
 * @param k       The candidate's bin.
 * @param blades  The propeller's blades.
 * @return        The score.
 */
static uint64_t score_of(const vibe_peak_t *pk, uint32_t k, uint8_t blades)
{
    const int64_t pos = pos_q16(pk, k);
    uint64_t score = pk->p[k];
    const uint32_t j2 = harm_bin(pos, 2u);
    const bool use2 = !overlaps(j2, k);
    if (use2) {
        score += near3(pk, j2);
    }
    if (blades >= 3u) {
        const uint32_t jb = harm_bin(pos, blades);
        if (!overlaps(jb, k) && !(use2 && overlaps(jb, j2))) {
            score += near3(pk, jb);
        }
    }
    return score;
}

/**
 * @brief Whether bin @p j lies in the three bins around the 2x or, for 3
 *        blades or more, the blade-pass of the candidate in bin @p k.
 *
 * @param pk      The finder, its powers formed.
 * @param k       The candidate's bin.
 * @param j       The other bin.
 * @param blades  The propeller's blades.
 * @return        true when @p j is one of @p k's harmonics.
 */
static bool explains(const vibe_peak_t *pk, uint32_t k, uint32_t j, uint8_t blades)
{
    const int64_t pos = pos_q16(pk, k);
    return overlaps(harm_bin(pos, 2u), j)
           || (blades >= 3u && overlaps(harm_bin(pos, blades), j));
}

/**
 * @brief Whether bin @p k is a candidate: a local maximum at least
 *        VIBE_PEAK_SNR times the floor.
 *
 * @param pk     The finder, its powers formed.
 * @param k      The bin, 1 to N/2 - 1.
 * @param floor  The floor's power.
 * @return       true for a candidate.
 */
static bool candidate(const vibe_peak_t *pk, uint32_t k, uint64_t floor)
{
    const uint64_t pv = pk->p[k];
    return pv >= pk->p[k - 1u] && pv >= pk->p[k + 1u] && pv / VIBE_PEAK_SNR >= floor;
}

bool vibe_peak_find(vibe_peak_t *pk, const int16_t *x, uint32_t fs_mhz,
                    uint32_t lo_mhz, uint32_t hi_mhz, uint8_t blades,
                    vibe_peak_res_t *out)
{
    memset(out, 0, sizeof(*out));
    if (fs_mhz == 0u) {
        return false;
    }
    int64_t sum = 0;
    for (uint32_t n = 0; n < VIBE_PEAK_N; ++n) {
        sum += x[n];
    }
    const int32_t mean = (int32_t)(sum / (int64_t)VIBE_PEAK_N);
    for (uint32_t n = 0; n < VIBE_PEAK_N; ++n) {
        int32_t v = x[n] - mean;
        v = v > 32767 ? 32767 : (v < -32768 ? -32768 : v);
        pk->re[n] = (v * hann(pk, n) + (1 << 14)) >> 15;
        pk->im[n] = 0;
    }
    fft(pk);
    for (uint32_t k = 0; k <= VIBE_PEAK_N / 2u; ++k) {
        const int64_t r = pk->re[k];
        const int64_t i = pk->im[k];
        pk->p[k] = (uint64_t)(r * r) + (uint64_t)(i * i);
    }

    /* The band in bins: bin k is k fs / N.  The bins that hold the band's
     * ends count: a peak at 10Hz lies in bin 6 (6.4), one at 640Hz in bin
     * 410 (409.6). */
    const uint64_t n64 = VIBE_PEAK_N;
    uint64_t klo = (uint64_t)lo_mhz * n64 / fs_mhz;
    uint64_t khi = ((uint64_t)hi_mhz * n64 + fs_mhz - 1u) / fs_mhz;
    /* A band of fewer than VIBE_PEAK_MIN_BINS bins (a low rpm's +-8%)
     * widens around its middle, so a peak and its neighbours fit. */
    if (khi < klo + VIBE_PEAK_MIN_BINS - 1u) {
        const uint64_t mid = (klo + khi) / 2u;
        klo = mid > VIBE_PEAK_MIN_BINS / 2u ? mid - VIBE_PEAK_MIN_BINS / 2u : 0u;
        khi = mid + VIBE_PEAK_MIN_BINS / 2u;
    }
    klo = klo < 2u ? 2u : klo;
    khi = khi > VIBE_PEAK_N / 2u - 2u ? VIBE_PEAK_N / 2u - 2u : khi;
    if (khi < klo) {
        return false;
    }
    /* The floor from every usable bin, not the band: a narrow band is
     * mostly the peak's own main lobe. */
    const uint32_t nb = VIBE_PEAK_N / 2u - 3u;
    memcpy(pk->tmp, &pk->p[2], nb * sizeof(pk->p[0]));
    uint64_t floor = select_kth(pk->tmp, nb, nb / 2u);
    floor = floor ? floor : 1u;

    uint64_t best = 0u;
    uint32_t kb = 0u;
    for (uint32_t k = (uint32_t)klo; k <= (uint32_t)khi; ++k) {
        if (!candidate(pk, k, floor)) {
            continue;
        }
        /* On equal scores the lower bin stands. */
        const uint64_t score = score_of(pk, k, blades);
        if (score > best) {
            best = score;
            kb = k;
        }
    }
    if (kb == 0u) {
        return false;
    }
    /* A candidate that the winner explains and that explains the winner,
     * scoring within VIBE_PEAK_AMBIG_DIV of it: either could be the 1x. */
    for (uint32_t k = (uint32_t)klo; k <= (uint32_t)khi && !out->ambig; ++k) {
        if (overlaps(k, kb) || !candidate(pk, k, floor)) {
            continue;
        }
        out->ambig = score_of(pk, k, blades) >= best / VIBE_PEAK_AMBIG_DIV
                     && explains(pk, kb, k, blades) && explains(pk, k, kb, blades);
    }
    const int64_t at = pos_q16(pk, kb);
    out->found = true;
    out->bin = kb;
    out->snr = (uint32_t)(pk->p[kb] / floor > UINT32_MAX ? UINT32_MAX : pk->p[kb] / floor);
    out->f_mhz = (uint32_t)(((uint64_t)at * fs_mhz + (n64 << 15)) / (n64 << 16));
    return true;
}

void vibe_peak_band(uint32_t rpm, uint32_t pct, uint32_t fs_mhz, uint32_t odr_mhz,
                    uint32_t *lo_mhz, uint32_t *hi_mhz)
{
    /* The 1x frequency, rpm/60 in Hz on the host's clock, is
     * rpm/60 x fs/odr on the samples'. */
    const uint64_t odr = odr_mhz ? odr_mhz : 1u;
    const uint64_t f = ((uint64_t)rpm * 1000u * fs_mhz + 30u * odr) / (60u * odr);
    const uint64_t w = f * pct / 100u;
    *lo_mhz = (uint32_t)(f > w ? f - w : 0u);
    const uint64_t hi = f + w;
    *hi_mhz = (uint32_t)(hi > UINT32_MAX ? UINT32_MAX : hi);
}
