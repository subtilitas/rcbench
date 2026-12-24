/**
 * @file
 * @brief The strip's modes, colour ramp and brightness (ledstrip.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "ledstrip.h"

#include <string.h>

/**
 * @brief a x 255 / b rounded, for 0 <= a <= b and b > 0, in 64 bits.
 * @param a the part
 * @param b the whole
 * @return 0 to 255
 */
static uint8_t share_of(int64_t a, int64_t b)
{
    return (uint8_t)((a * 255 + b / 2) / b);
}

uint8_t ls_share_power(int32_t power_mw, int32_t peak_mw)
{
    if (peak_mw < LS_PEAK_MIN_MW || power_mw <= 0) {
        return 0;
    }
    if (power_mw >= peak_mw) {
        return 255;
    }
    return share_of(power_mw, peak_mw);
}

uint8_t ls_share_temp(int32_t temp_x16)
{
    if (temp_x16 <= LS_T_LO_X16) {
        return 0;
    }
    if (temp_x16 >= LS_T_HI_X16) {
        return 255;
    }
    return share_of(temp_x16 - LS_T_LO_X16, LS_T_HI_X16 - LS_T_LO_X16);
}

int ls_share(ls_mode_t mode, const ls_input_t *in)
{
    if (in == NULL) {
        return -1;
    }
    switch (mode) {
    case LS_MODE_POWER:
        return ls_share_power(in->power_mw, in->peak_mw);
    case LS_MODE_TEMP:
        return in->temp_ok ? ls_share_temp(in->temp_x16) : -1;
    case LS_MODE_OFF:
    default:
        return -1;
    }
}

uint8_t ls_bright(uint8_t share)
{
    return (uint8_t)(LS_B_MIN
                     + ((255u - LS_B_MIN) * share + 127u) / 255u);
}

void ls_ramp(uint8_t share, uint8_t rgb[3])
{
    memcpy(rgb, ls_ramp_rgb[share], 3);
}

bool ls_chip_rgb(ls_mode_t mode, const ls_input_t *in, uint8_t rgb[3])
{
    if (mode != LS_MODE_POWER && mode != LS_MODE_TEMP) {
        return false;
    }
    const int share = ls_share(mode, in);
    ls_ramp(share < 0 ? 0 : (uint8_t)share, rgb);
    return true;
}

ls_cap_t ls_build(ls_frame_t *f, ls_mode_t mode, const ls_input_t *in)
{
    memset(f->grb, 0, sizeof f->grb);
    const int share = ls_share(mode, in);
    if (share >= 0) {
        const uint8_t *c = ls_ramp_rgb[share];
        const unsigned b = ls_bright((uint8_t)share);
        const uint8_t g = (uint8_t)(c[1] * b / 255u);
        const uint8_t r = (uint8_t)(c[0] * b / 255u);
        const uint8_t bl = (uint8_t)(c[2] * b / 255u);
        for (size_t i = 0; i < LS_N; ++i) {
            f->grb[i * LS_BYTES_PER_LED + 0] = g;
            f->grb[i * LS_BYTES_PER_LED + 1] = r;
            f->grb[i * LS_BYTES_PER_LED + 2] = bl;
        }
    }
    return ls_limit(f->grb, LS_N, NULL);
}
