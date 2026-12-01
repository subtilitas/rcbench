/**
 * @file
 * @brief The display node's LED strip light: colour ramp, brightness,
 *        modes and the 0.80A current cap, in pure C.
 *
 * The strip is 28 WS2812B LEDs at 160 LED/m.  A mode (POWER or
 * TEMPERATURE) turns its input into a share of 0 to 255.  The share picks
 * a colour on the ramp from teal (26, 217, 242) at 0 to orange
 * (255, 89, 20) at 255 along u = share^0.8, and a brightness from
 * LS_B_MIN (38, 15%) at 0 to 255 at 255, linear.  Each byte that goes out
 * is colour x brightness / 255, floored, in G, R, B order.
 *
 * The cap works on those final bytes, integer only.  Per LED the model is
 * I = LS_I_Q_UA + (g + r + b) / 255 x LS_I_CH_UA.  With S the sum of all
 * 3N bytes, the channel budget is B = LS_CAP_UA - N x LS_I_Q_UA and the
 * largest allowed sum is S_max = floor(B x 255 / LS_I_CH_UA): 9,450 for
 * 28 LEDs.  A frame with S > S_max has every byte b replaced by
 * floor(b x S_max / S), so its sum is at most S_max.  The check then
 * recomputes the estimate N x LS_I_Q_UA + ceil(S' x LS_I_CH_UA / 255)
 * from the bytes and turns a frame above LS_CAP_UA all off.  Full white
 * (S 21,420) comes out at bytes of 112, S' 9,408, 796,683µA.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef LEDSTRIP_H
#define LEDSTRIP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief LEDs on the display node's strip. */
#define LS_N 28
/** @brief Bytes a LED: G, R, B. */
#define LS_BYTES_PER_LED 3
/** @brief Bytes of the strip's frame. */
#define LS_FRAME_BYTES (LS_N * LS_BYTES_PER_LED)
/** @brief The strip's current cap, µA (owner, 2026-11-30; decision D11). */
#define LS_CAP_UA 800000u
/** @brief Current of one channel at byte 255, µA (owner's figure). */
#define LS_I_CH_UA 20000u
/** @brief Idle current of one LED with all channels at 0, µA (decision D12). */
#define LS_I_Q_UA 2100u

/** @brief Brightness at share 0: 38 of 255, 15% (decision D4). */
#define LS_B_MIN 38u
/** @brief POWER mode: below this run peak the share is 0, mW (decision D4). */
#define LS_PEAK_MIN_MW 100000
/** @brief TEMPERATURE mode: teal at 24C, in 1/16C steps (decision D8). */
#define LS_T_LO_X16 (24 * 16)
/** @brief TEMPERATURE mode: orange at 70C, in 1/16C steps (decision D8). */
#define LS_T_HI_X16 (70 * 16)

/** @brief What the strip follows; the values are the stored LIGHT setting. */
typedef enum {
    LS_MODE_OFF   = 0, /**< all LEDs off */
    LS_MODE_POWER = 1, /**< window power against the run's peak power */
    LS_MODE_TEMP  = 2, /**< the hottest temperature sensor, 24C to 70C */
} ls_mode_t;

/** @brief The inputs of one strip frame. */
typedef struct {
    int32_t power_mw; /**< the latest window's power, mW */
    int32_t peak_mw;  /**< the run's peak window power, mW */
    int32_t temp_x16; /**< the hottest answering sensor, 1/16C */
    bool    temp_ok;  /**< false: no sensor answers, the strip is dark */
} ls_input_t;

/** @brief One frame of the strip, G, R, B a LED, as it goes out. */
typedef struct {
    uint8_t grb[LS_FRAME_BYTES]; /**< 3 bytes a LED */
} ls_frame_t;

/** @brief What the cap did to a frame. */
typedef enum {
    LS_CAP_PASS    = 0, /**< under the cap: unchanged */
    LS_CAP_SCALED  = 1, /**< over the cap: every byte scaled down */
    LS_CAP_OFF     = 2, /**< idle current alone reaches the cap: all off */
    LS_CAP_REFUSED = 3, /**< the check found it above the cap: all off */
} ls_cap_t;

/** @brief The colour ramp: 256 RGB entries, share 0 to 255 (ledstrip_ramp.c). */
extern const uint8_t ls_ramp_rgb[256][3];

/**
 * @brief The POWER share: window power over the run's peak power.
 * @param power_mw the window's power, mW
 * @param peak_mw  the run's peak window power, mW
 * @return 0 to 255, rounded; 0 for a peak under LS_PEAK_MIN_MW and for
 *         power at or below 0; 255 at or above the peak
 */
uint8_t ls_share_power(int32_t power_mw, int32_t peak_mw);

/**
 * @brief The TEMPERATURE share: 24C to 70C onto 0 to 255, clamped.
 * @param temp_x16 the hottest sensor, 1/16C
 * @return 0 at or below 24C, 255 at or above 70C, rounded between
 */
uint8_t ls_share_temp(int32_t temp_x16);

/**
 * @brief The share a mode takes from its inputs.
 * @param mode the light mode
 * @param in   the inputs; NULL counts as no input
 * @return 0 to 255, or -1 when the strip is dark: mode OFF, an unknown
 *         mode, no input, or TEMPERATURE without an answering sensor
 */
int ls_share(ls_mode_t mode, const ls_input_t *in);

/**
 * @brief The brightness at a share: LS_B_MIN at 0 to 255 at 255, linear.
 * @param share 0 to 255
 * @return 38 to 255, rounded
 */
uint8_t ls_bright(uint8_t share);

/**
 * @brief The ramp colour of a share, before brightness.
 * @param share 0 to 255
 * @param rgb   receives R, G, B
 */
void ls_ramp(uint8_t share, uint8_t rgb[3]);

/**
 * @brief The top bar chip's colour: the ramp colour before brightness, so
 *        the chip stays readable while the strip is dim (decision D4).
 * @param mode the light mode
 * @param in   the inputs; NULL counts as no input
 * @param rgb  receives R, G, B; the colour of share 0 when the strip is
 *             dark in POWER or TEMPERATURE
 * @return false for mode OFF or an unknown mode (the view draws grey,
 *         @p rgb is left as it is), true otherwise
 */
bool ls_chip_rgb(ls_mode_t mode, const ls_input_t *in, uint8_t rgb[3]);

/**
 * @brief Build the strip's frame for a mode, capped and checked.
 * @param f    receives the frame
 * @param mode the light mode
 * @param in   the inputs; NULL counts as no input
 * @return what the cap did (ls_limit())
 */
ls_cap_t ls_build(ls_frame_t *f, ls_mode_t mode, const ls_input_t *in);

/**
 * @brief The current estimate of a frame, rounded up.
 * @param grb the bytes, 3 a LED
 * @param n   LEDs
 * @return n x LS_I_Q_UA + ceil(S x LS_I_CH_UA / 255), µA, S the byte sum;
 *         UINT32_MAX when it does not fit 32 bits
 */
uint32_t ls_estimate_ua(const uint8_t *grb, size_t n);

/**
 * @brief The largest byte sum within the cap for a strip of n LEDs.
 * @param n LEDs
 * @return floor((LS_CAP_UA - n x LS_I_Q_UA) x 255 / LS_I_CH_UA), or -1
 *         when the idle current alone reaches the cap
 */
int32_t ls_sum_max(size_t n);

/**
 * @brief Scale a frame's bytes so its estimate stays within the cap.
 * @param grb the bytes, 3 a LED, changed in place
 * @param n   LEDs
 * @return LS_CAP_PASS, LS_CAP_SCALED (every byte b is now
 *         floor(b x S_max / S)) or LS_CAP_OFF (all bytes 0)
 */
ls_cap_t ls_cap(uint8_t *grb, size_t n);

/**
 * @brief Recompute a frame's estimate from its bytes; above the cap, turn
 *        it all off.
 * @param grb the bytes, 3 a LED, zeroed when refused
 * @param n   LEDs
 * @return true when the estimate is at most LS_CAP_UA and the frame is
 *         unchanged, false when it was refused and zeroed
 */
bool ls_check(uint8_t *grb, size_t n);

/**
 * @brief The cap and the check, in that order: the one call before every
 *        transmit.
 * @param grb    the bytes, 3 a LED, changed in place
 * @param n      LEDs
 * @param est_ua receives the estimate of the frame as it now is, µA; may
 *               be NULL
 * @return what ls_cap() did, or LS_CAP_REFUSED when the check zeroed it
 */
ls_cap_t ls_limit(uint8_t *grb, size_t n, uint32_t *est_ua);

#endif /* LEDSTRIP_H */
