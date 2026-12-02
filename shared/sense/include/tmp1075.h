/**
 * @file
 * @brief The TI TMP1075 temperature sensor on I2C (Inter-Integrated
 * Circuit): its register codec and two reads over sense_bus.h.
 *
 * Written from the datasheet, TI SBOS854F (March 2018, revised June 2024).
 * Tables and sections below are that document's.
 *
 * Registers (Table 7-5): TEMP 00h (reset 0000h), CFGR 01h (reset 00FFh),
 * LLIM 02h (4B00h), HLIM 03h (5000h), DIEID 0Fh (7500h, read only; the
 * TMP1075N has no DIEID).  Every register is 16 bits, most significant
 * byte first.
 *
 * Temperature (Section 7.3.1, Table 7-1): 12 bits, two's complement, in
 * bits 15-4, 0.0625°C a step; bits 3-0 read 0.  7FF0h is 127.9375°C,
 * FFF0h -0.0625°C, 8000h -128°C.  After power-up or a reset TEMP reads
 * 0°C until the first conversion ends.
 *
 * Conversion (Table 7-8, Section 6.5): the configuration's reset value
 * leaves the part in continuous conversion (SD 0) at a 27.5ms cycle (R1:R0
 * 00); one active conversion takes 5.5ms (4.5ms to 7ms in one-shot mode).
 * This code writes no register: CFGR keeps its power-on value.
 *
 * Address (Table 7-2): A2, A1 and A0 on GND or V+ give 0x48 to 0x4F; A0
 * or A1 on SDA or SCL give 0x40 to 0x47 and 0x50 to 0x5F.  0x40 to 0x4F is
 * the INA228's range too: an INA228's search tells the two apart by
 * MANUFACTURER_ID and DEVICE_ID, a TMP1075's check by DIEID.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "sense_bus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Registers, Table 7-5. */
enum {
    TMP1075_TEMP  = 0x00,  /**< the temperature, read only */
    TMP1075_CFGR  = 0x01,  /**< the configuration */
    TMP1075_LLIM  = 0x02,  /**< the low limit */
    TMP1075_HLIM  = 0x03,  /**< the high limit */
    TMP1075_DIEID = 0x0F,  /**< the device ID, read only */
};

#define TMP1075_DIE_ID     0x7500u  /**< DIEID's value, Tables 7-5 and 7-11 */
#define TMP1075_CFGR_RESET 0x00FFu  /**< CFGR at power-on, Table 7-5 */
#define TMP1075_ADDR_MIN     0x40u  /**< the lowest address, Table 7-2 */
#define TMP1075_ADDR_MAX     0x5Fu  /**< the highest */
#define TMP1075_ADDR_GND_MIN 0x48u  /**< A2, A1, A0 on GND: 0x48 */
#define TMP1075_ADDR_GND_MAX 0x4Fu  /**< A2, A1, A0 on V+: 0x4F */
#define TMP1075_CYCLE_US    27500u  /**< the conversion cycle at R1:R0 00, µs */

/**
 * @brief TEMP in 0.0625°C steps (Table 7-1).
 *
 * @param raw The register's 16 bits.
 * @return -2048 to 2047: -128°C to 127.9375°C.
 */
int16_t tmp1075_steps(uint16_t raw);

/**
 * @brief TEMP in m°C, rounded half away from zero.
 *
 * @param raw The register's 16 bits.
 * @return -128000 to 127938.
 */
int32_t tmp1075_mdegc(uint16_t raw);

/**
 * @brief Whether a DIEID read names a TMP1075.
 *
 * @param dieid The register's value.
 * @return true for 7500h.
 */
bool tmp1075_id_ok(uint16_t dieid);

/**
 * @brief Read DIEID: whether a TMP1075 answers at @p addr.  The pointer
 * write selects the register and writes none.
 *
 * @param bus The bus.
 * @param addr The address.
 * @param is Receives true for a TMP1075's DIEID; may be NULL.
 * @return SENSE_OK, SENSE_NACK for no part, or another wire error.
 */
sense_err_t tmp1075_check(sense_bus_t *bus, uint8_t addr, bool *is);

/**
 * @brief Read TEMP.
 *
 * @param bus The bus.
 * @param addr The address.
 * @param mdegc Receives the temperature, m°C, on SENSE_OK.
 * @return SENSE_OK, or the wire's error.
 */
sense_err_t tmp1075_read(sense_bus_t *bus, uint8_t addr, int32_t *mdegc);

#ifdef __cplusplus
}
#endif
