/**
 * @file node_rface.c
 * @brief The INA228's full scale and an I2C SCAN line for the touch-face
 *        boards' screens (node_rface.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_rface.h"

#include <stdio.h>

/** @brief The INA228's shunt full scale, µV, at ADCRANGE 0 and 1. @{ */
#define FS0_UV 163840
#define FS1_UV 40960 /**< ADCRANGE 1 */
/** @} */

int32_t nrf_fs_ma(uint32_t shunt_uohm, uint8_t adcrange)
{
    if (shunt_uohm == 0u) {
        return 0;
    }
    const int64_t uv = adcrange != 0u ? FS1_UV : FS0_UV;
    return (int32_t)(uv * 1000 / (int64_t)shunt_uohm);
}

void nrf_scan_line(const nscan_part_t *parts, size_t n_parts,
                   const nscan_t *r, uint8_t addr, char *buf, size_t n)
{
    const char *part = nscan_part(parts, n_parts, addr);
    if (part == NULL && nscan_is_ina228(r, addr)) {
        part = "INA228";
    } else if (part == NULL && nscan_is_tmp1075(r, addr)) {
        part = "TMP1075";
    }
    if (part != NULL) {
        snprintf(buf, n, "0x%02X %s", (unsigned)addr, part);
    } else {
        snprintf(buf, n, "0x%02X", (unsigned)addr);
    }
}
