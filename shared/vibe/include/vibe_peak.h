/**
 * @file
 * @brief The rotor's 1x frequency found in the vibration itself: a
 *        spectrum of the last VIBE_PEAK_N samples and the strongest
 *        fundamental whose harmonics stand with it.
 *
 * Without an index pulse the frequency comes from the panel (the ESC's
 * telemetry, the phase tap or a typed rpm) or from the signal.  This
 * module finds it in the signal, and holds the panel's rpm to the
 * frequency the sensor actually sees, on the sensor's own clock.
 *
 * Spectrum.  The mean is removed, a Hann window applied, a 2,048-point
 * radix-2 FFT (fast Fourier transform) taken in 32-bit integers (a 16-bit
 * sample times a Q15 window grows by at most 2^11 in 11 stages: 2^26) and
 * the power of each bin formed in 64 bits.
 *
 * Choice.  The noise floor is the median power of bins 2 to N/2 - 2.  A
 * band narrower than VIBE_PEAK_MIN_BINS widens around its middle.  A
 * candidate bin is a local maximum in the band at least VIBE_PEAK_SNR
 * times the floor.  Its neighbours place it between bins by the exact
 * two-bin formula for a Hann window; its score adds the strongest of the
 * three bins around twice and around blades times that position (the 2x
 * and the blade-pass, folded at fs/2), so a strong blade-pass beside a
 * weak 1x does not pass for the 1x.  The best score wins.
 *
 * Ambiguity.  When another candidate and the winner are each other's 2x
 * or blade-pass and the other scores at least 1/VIBE_PEAK_AMBIG_DIV of the
 * winner, the two explain each other and noise picks between them: the
 * result carries ambig, and only an rpm from outside (a narrow band)
 * settles it.
 *
 * Integer only.  Pure C, no SDK.  Host-tested in test_vibe_peak.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Samples a spectrum takes: 640ms at 3,200Hz, 1.5625Hz a bin. */
#define VIBE_PEAK_N 2048u
/** @brief log2 of VIBE_PEAK_N. */
#define VIBE_PEAK_LOG2 11u
/** @brief The fewest bins a band holds: a narrower one widens around its
 *         middle (7 bins, 10.9Hz at 3,200Hz). */
#define VIBE_PEAK_MIN_BINS 7u
/** @brief The power over the floor a peak needs: 20, 13dB. */
#define VIBE_PEAK_SNR 20u
/** @brief A candidate scoring 1/2 of the winner or more that is the
 *         winner's 2x or blade-pass, and whose own 2x or blade-pass is the
 *         winner, makes the result ambiguous. */
#define VIBE_PEAK_AMBIG_DIV 2u

/** @brief The finder's tables and work space: about 38kB. */
typedef struct {
    int16_t  cosq[VIBE_PEAK_N / 2];   /**< cos(2 pi k / N), Q15 */
    int16_t  sinq[VIBE_PEAK_N / 2];   /**< sin(2 pi k / N), Q15 */
    int32_t  re[VIBE_PEAK_N];         /**< the transform, real parts */
    int32_t  im[VIBE_PEAK_N];         /**< imaginary parts */
    uint64_t p[VIBE_PEAK_N / 2 + 1];  /**< power of bins 0 to N/2 */
    uint64_t tmp[VIBE_PEAK_N / 2 + 1]; /**< the median's scratch */
} vibe_peak_t;

/** @brief A peak. */
typedef struct {
    bool     found;    /**< a peak cleared VIBE_PEAK_SNR in the band */
    uint32_t f_mhz;    /**< its frequency on the samples' clock, mHz */
    uint32_t snr;      /**< its power over the floor, whole */
    uint32_t bin;      /**< the bin it lies in */
    bool     ambig;    /**< another peak in the band and this one are each
                            other's 2x or blade-pass, folded at fs/2, and
                            score within VIBE_PEAK_AMBIG_DIV of each other:
                            the band alone cannot tell which is the 1x */
} vibe_peak_res_t;

/**
 * @brief Fills the tables.
 *
 * @param pk  The finder.
 */
void vibe_peak_init(vibe_peak_t *pk);

/**
 * @brief Finds the 1x in VIBE_PEAK_N samples.
 *
 * @param pk      The finder.
 * @param x       The samples, oldest first, VIBE_PEAK_N of them.
 * @param fs_mhz  Their rate, mHz (3,200,000 at 3,200Hz).
 * @param lo_mhz  The band's lowest frequency, mHz.
 * @param hi_mhz  Its highest; held below fs/2.
 * @param blades  The blade count for the blade-pass, 0 or 1 for none.
 * @param out     The peak.
 * @return        out->found.
 */
bool vibe_peak_find(vibe_peak_t *pk, const int16_t *x, uint32_t fs_mhz,
                    uint32_t lo_mhz, uint32_t hi_mhz, uint8_t blades,
                    vibe_peak_res_t *out);

/**
 * @brief The band to search around an rpm, on the samples' clock: the rpm
 *        is on the host's clock, the samples on the sensor's.
 *
 * @param rpm        The rpm, > 0.
 * @param pct        Half the band's width, % of the frequency.
 * @param fs_mhz     The samples' nominal rate, mHz.
 * @param odr_mhz    Their measured rate on the host's clock, mHz.
 * @param lo_mhz     Receives the band's lowest frequency.
 * @param hi_mhz     Receives its highest.
 */
void vibe_peak_band(uint32_t rpm, uint32_t pct, uint32_t fs_mhz, uint32_t odr_mhz,
                    uint32_t *lo_mhz, uint32_t *hi_mhz);

#ifdef __cplusplus
}
#endif
