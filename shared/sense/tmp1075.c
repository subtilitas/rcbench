/**
 * @file
 * @brief The TMP1075 codec and its two reads.
 *
 * See tmp1075.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "tmp1075.h"

#include <stddef.h>

int16_t tmp1075_steps(uint16_t raw)
{
    return (int16_t)(sense_sext32((uint32_t)raw >> 4u, 12u));
}

int32_t tmp1075_mdegc(uint16_t raw)
{
    /* 62.5m°C a step: steps x 125 / 2, halves away from zero. */
    const int32_t n = (int32_t)tmp1075_steps(raw) * 125;
    return n >= 0 ? (n + 1) / 2 : -((-n + 1) / 2);
}

bool tmp1075_id_ok(uint16_t dieid)
{
    return dieid == TMP1075_DIE_ID;
}

/**
 * @brief One 16-bit register read, its result noted on the bus: a NACK is
 * a missing part, not a bus error.
 *
 * @param bus The bus.  @param addr The address.  @param reg The register.
 * @param v Receives the value on SENSE_OK.
 * @return The wire's result; SENSE_STUCK while the bus is stuck.
 */
static sense_err_t read16(sense_bus_t *bus, uint8_t addr, uint8_t reg,
                          uint16_t *v)
{
    if (bus == NULL || bus->io.read == NULL) {
        return SENSE_NACK;
    }
    if (bus->stuck && !bus->trial) {
        return SENSE_STUCK;
    }
    uint8_t b[2];
    const sense_err_t e = bus->io.read(bus->io.ctx, addr, reg, b, sizeof b);
    sense_bus_note(bus, e);
    if (e == SENSE_OK) {
        *v = sense_be16(b);
    }
    return e;
}

sense_err_t tmp1075_check(sense_bus_t *bus, uint8_t addr, bool *is)
{
    uint16_t v = 0u;
    const sense_err_t e = read16(bus, addr, TMP1075_DIEID, &v);
    if (is != NULL) {
        *is = e == SENSE_OK && tmp1075_id_ok(v);
    }
    return e;
}

sense_err_t tmp1075_read(sense_bus_t *bus, uint8_t addr, int32_t *mdegc)
{
    uint16_t v = 0u;
    const sense_err_t e = read16(bus, addr, TMP1075_TEMP, &v);
    if (e == SENSE_OK && mdegc != NULL) {
        *mdegc = tmp1075_mdegc(v);
    }
    return e;
}
