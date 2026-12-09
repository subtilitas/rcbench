/**
 * @file
 * @brief The INA3221.
 *
 * See ina3221.h; tables and sections are TI SBOS576C's.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ina3221.h"

#include <string.h>

/** @brief Ends of the 13-bit range: 7FF8h and 8000h (§8.2.2). */
#define CODE13_MAX   4095
#define CODE13_MIN (-4096)  /**< lowest 13-bit code */

uint16_t ina3221_config(uint8_t channels, uint8_t avg, uint8_t vbusct,
                        uint8_t vshct, uint8_t mode)
{
    unsigned v = 0u;
    if ((channels & 1u) != 0u) {
        v |= INA3221_CONFIG_CH1EN;
    }
    if ((channels & 2u) != 0u) {
        v |= INA3221_CONFIG_CH2EN;
    }
    if ((channels & 4u) != 0u) {
        v |= INA3221_CONFIG_CH3EN;
    }
    v |= ((unsigned)(avg & 7u) << 9) | ((unsigned)(vbusct & 7u) << 6)
       | ((unsigned)(vshct & 7u) << 3) | (mode & 7u);
    return (uint16_t)v;
}

uint8_t ina3221_channels(uint16_t config)
{
    uint8_t ch = 0u;
    if ((config & INA3221_CONFIG_CH1EN) != 0u) {
        ch |= 1u;
    }
    if ((config & INA3221_CONFIG_CH2EN) != 0u) {
        ch |= 2u;
    }
    if ((config & INA3221_CONFIG_CH3EN) != 0u) {
        ch |= 4u;
    }
    return ch;
}

uint32_t ina3221_ct_us(uint8_t code)
{
    static const uint16_t k_us[8] = { 140, 204, 332, 588, 1100, 2116, 4156, 8244 };
    return k_us[code & 7u];
}

uint32_t ina3221_cycle_us(uint16_t config)
{
    const unsigned mode = config & 7u;
    if ((mode & 4u) == 0u || mode == 4u) {
        return 0u;            /* 000b and 100b power down; 001b to 011b one shot */
    }
    uint32_t per = 0u;
    if ((mode & 1u) != 0u) {
        per += ina3221_ct_us((uint8_t)((config >> 3) & 7u));
    }
    if ((mode & 2u) != 0u) {
        per += ina3221_ct_us((uint8_t)((config >> 6) & 7u));
    }
    const uint8_t ch = ina3221_channels(config);
    const uint32_t n = (uint32_t)(ch & 1u) + ((ch >> 1) & 1u) + ((ch >> 2) & 1u);
    return per * n;
}

bool ina3221_identity_ok(uint16_t maker, uint16_t die)
{
    return maker == INA3221_MAKER_ID && die == INA3221_DIE;
}

int32_t ina3221_code13(uint16_t raw)
{
    return sense_sext32((uint32_t)raw >> 3, 13u);
}

sense_value_t ina3221_current_ua(uint32_t shunt_uohm, int32_t code)
{
    sense_value_t v = { 0, SENSE_CLIP_NONE };
    if (code >= CODE13_MAX) {
        v.clip = SENSE_CLIP_HIGH;
    } else if (code <= CODE13_MIN) {
        v.clip = SENSE_CLIP_LOW;
    } else {
        /* 40µV / R[µΩ] = 40 × 10^6 / R µA a step. */
        v.value = (int32_t)((int64_t)code * 40000000 / (int64_t)shunt_uohm);
    }
    return v;
}

int32_t ina3221_end_ua(uint32_t shunt_uohm, sense_clip_t end)
{
    if (end == SENSE_CLIP_NONE || shunt_uohm == 0u) {
        return 0;
    }
    const int64_t code = (end == SENSE_CLIP_HIGH) ? CODE13_MAX : CODE13_MIN;
    return (int32_t)(code * 40000000 / (int64_t)shunt_uohm);
}

int32_t ina3221_bus_mv(int32_t code)
{
    return code * 8;
}

/* -------------------------------------------------------------- driver */

ina3221_setup_err_t ina3221_init(ina3221_t *d, sense_bus_t *bus, uint8_t addr,
                                 uint32_t shunt_uohm, uint16_t config)
{
    const uint32_t each[INA3221_CHANNELS] = { shunt_uohm, shunt_uohm,
                                              shunt_uohm };
    const ina3221_setup_err_t e = ina3221_init_shunts(d, bus, addr, each,
                                                      config);
    /* One shunt for all three: too small is said first, as the one
     * value of the set-up that is wrong whatever the channels. */
    if (e == INA3221_SETUP_NO_CHANNEL && shunt_uohm < INA3221_SHUNT_MIN_UOHM) {
        return INA3221_SETUP_NO_SHUNT;
    }
    return e;
}

ina3221_setup_err_t ina3221_init_shunts(ina3221_t *d, sense_bus_t *bus,
                                        uint8_t addr,
                                        const uint32_t *shunt_uohm,
                                        uint16_t config)
{
    memset(d, 0, sizeof *d);
    d->part.bus  = bus;
    d->part.addr = addr;
    if (addr < INA3221_ADDR_MIN || addr > INA3221_ADDR_MAX) {
        return INA3221_SETUP_BAD_ADDR;
    }
    const uint8_t on = ina3221_channels(config);
    for (unsigned k = 0; k < INA3221_CHANNELS; ++k) {
        if ((on & (1u << k)) != 0u
            && shunt_uohm[k] < INA3221_SHUNT_MIN_UOHM) {
            return INA3221_SETUP_NO_SHUNT;
        }
    }
    if (on == 0u) {
        return INA3221_SETUP_NO_CHANNEL;
    }
    sense_part_init(&d->part, bus, addr);
    for (unsigned k = 0; k < INA3221_CHANNELS; ++k) {
        d->shunt_uohm[k] = ((on & (1u << k)) != 0u) ? shunt_uohm[k] : 0u;
    }
    d->config     = (uint16_t)(config & (uint16_t)~INA3221_CONFIG_RST);
    return INA3221_SETUP_OK;
}

uint16_t ina3221_crit_reg(uint32_t shunt_uohm, uint32_t limit_ma)
{
    if (limit_ma == 0u) {
        return 0x7FF8u;
    }
    /* mA x µΩ / 1000 is µV; 40µV a step. */
    const uint64_t code = ((uint64_t)limit_ma * shunt_uohm) / 40000u;
    return (uint16_t)(((code > 4095u) ? 4095u : (unsigned)code) << 3);
}

void ina3221_read_only(ina3221_t *d)
{
    if (d->part.state == SENSE_PART_UNSET) {
        return;
    }
    d->ro      = true;
    d->crit_on = false;
}

void ina3221_set_crit(ina3221_t *d, const uint16_t *limit_ma)
{
    d->crit_on = false;
    if (d->ro) {
        return;                 /* the owner writes the limits */
    }
    const uint8_t on = ina3221_channels(d->config);
    for (unsigned k = 0; k < INA3221_CHANNELS; ++k) {
        const uint16_t ma = (limit_ma != NULL && (on & (1u << k)) != 0u)
                                ? limit_ma[k] : 0u;
        d->crit[k] = ina3221_crit_reg(d->shunt_uohm[k], ma);
        d->crit_on = d->crit_on || ma != 0u;
    }
}

bool ina3221_crit_held(const ina3221_t *d)
{
    return d->crit_on && d->part.state == SENSE_PART_ONLINE;
}

/**
 * @brief Read a 16-bit register.
 *
 * @param d The driver.
 * @param reg Register address.
 * @param v Receives the value.
 * @return true when the read succeeded.
 */
static bool read16(ina3221_t *d, uint8_t reg, uint16_t *v)
{
    uint8_t b[2];
    if (sense_bus_read(d->part.bus, d->part.addr, reg, b, sizeof b) != SENSE_OK) {
        return false;
    }
    *v = sense_be16(b);
    return true;
}

/**
 * @brief The probe's second half with limits: the three critical limits
 *        and Mask/Enable with CEN written and read back.
 *
 * @param d The driver, its Configuration taken.
 * @return SENSE_PART_ONLINE when all four read back as written,
 *       SENSE_PART_REFUSED when one differs, SENSE_PART_ABSENT when a
 *       transaction failed.
 */
static sense_state_t probe_crit(ina3221_t *d)
{
    for (unsigned k = 0; k <= INA3221_CHANNELS; ++k) {
        const uint8_t reg = (k < INA3221_CHANNELS)
                                ? (uint8_t)(INA3221_CRIT1 + 2u * k)
                                : (uint8_t)INA3221_MASK_ENABLE;
        const uint16_t v = (k < INA3221_CHANNELS) ? d->crit[k]
                                                  : (uint16_t)INA3221_ME_CEN;
        uint16_t back = 0u;
        if (sense_bus_write16(d->part.bus, d->part.addr, reg, v) != SENSE_OK
            || !read16(d, reg, &back)) {
            return SENSE_PART_ABSENT;
        }
        /* Mask/Enable reads its flags beside CEN, and the read clears
         * them: only CEN is compared. */
        const uint16_t mask = (k < INA3221_CHANNELS)
                                  ? 0xFFF8u : (uint16_t)INA3221_ME_CEN;
        if ((back & mask) != (v & mask)) {
            return SENSE_PART_REFUSED;
        }
    }
    return SENSE_PART_ONLINE;
}

/**
 * @brief Probe the part: identity, then the Configuration written and read back.
 *
 * @param d The driver.
 * @return SENSE_PART_ABSENT, SENSE_PART_WRONG_ID, SENSE_PART_REFUSED or
 *       SENSE_PART_ONLINE.
 */
static sense_state_t probe(ina3221_t *d)
{
    if (d->ro) {
        /* One read of the first enabled channel's shunt register: the
         * owner's set-up is neither read nor written. */
        const uint8_t on = ina3221_channels(d->config);
        unsigned k = 0u;
        while (k + 1u < INA3221_CHANNELS && (on & (1u << k)) == 0u) {
            ++k;
        }
        uint16_t v;
        return read16(d, (uint8_t)(INA3221_SHUNT1 + 2u * k), &v)
                   ? SENSE_PART_ONLINE : SENSE_PART_ABSENT;
    }
    if (!read16(d, INA3221_MANUFACTURER, &d->part.id_maker)
        || !read16(d, INA3221_DIE_ID, &d->part.id_device)) {
        return SENSE_PART_ABSENT;
    }
    if (!ina3221_identity_ok(d->part.id_maker, d->part.id_device)) {
        return SENSE_PART_WRONG_ID;
    }
    uint16_t back;
    if (sense_bus_write16(d->part.bus, d->part.addr, INA3221_CONFIG,
                          d->config) != SENSE_OK
        || !read16(d, INA3221_CONFIG, &back)) {
        return SENSE_PART_ABSENT;
    }
    if (back != d->config) {
        return SENSE_PART_REFUSED;
    }
    return d->crit_on ? probe_crit(d) : SENSE_PART_ONLINE;
}

bool ina3221_step(ina3221_t *d, uint32_t now_ms)
{
    if (sense_part_probe_due(&d->part, now_ms)) {
        sense_part_probed(&d->part, probe(d));
    }
    return d->part.state == SENSE_PART_ONLINE;
}

sense_state_t ina3221_state(const ina3221_t *d)
{
    return d->part.state;
}

/**
 * @brief Channel @p ch's register (shunt or bus, by @p first) when the set-up
 * converts it; 0 when it does not.
 *
 * @param d The driver.
 * @param ch Channel, 1 to 3.
 * @param first Register of channel 1: the shunt or the bus register.
 * @param mode_bit The Configuration mode bit that must be set: 1 for the shunt,
 *       2 for the bus.
 * @return The register address, or 0 when the channel is out of range, not
 *       enabled, or its mode bit is clear.
 */
static uint8_t channel_reg(const ina3221_t *d, uint8_t ch, uint8_t first,
                           unsigned mode_bit)
{
    if (ch < 1u || ch > INA3221_CHANNELS
        || (ina3221_channels(d->config) & (1u << (ch - 1u))) == 0u
        || (d->config & mode_bit) == 0u) {
        return 0u;
    }
    return (uint8_t)(first + 2u * (ch - 1u));
}

/**
 * @brief Read a 16-bit register value, 2 bytes.
 *
 * @param d The driver.
 * @param reg Register address.
 * @param raw Receives the value.
 * @return SENSE_OK, or the bus error.
 */
static sense_err_t read_reg(ina3221_t *d, uint8_t reg, uint16_t *raw)
{
    uint8_t b[2];
    const sense_err_t e = sense_part_read(&d->part, reg, b, sizeof b);
    if (e == SENSE_OK) {
        *raw = sense_be16(b);
    }
    return e;
}

sense_err_t ina3221_read_current(ina3221_t *d, uint8_t ch, sense_value_t *ua)
{
    const uint8_t reg = channel_reg(d, ch, INA3221_SHUNT1, 1u);
    if (reg == 0u) {
        return SENSE_BAD_ARG;
    }
    uint16_t raw = 0u;
    const sense_err_t e = read_reg(d, reg, &raw);
    if (e == SENSE_OK) {
        *ua = ina3221_current_ua(d->shunt_uohm[ch - 1u],
                                 ina3221_code13(raw));
    }
    return e;
}

sense_err_t ina3221_read_bus(ina3221_t *d, uint8_t ch, int32_t *mv)
{
    const uint8_t reg = channel_reg(d, ch, INA3221_BUS1, 2u);
    if (reg == 0u) {
        return SENSE_BAD_ARG;
    }
    uint16_t raw = 0u;
    const sense_err_t e = read_reg(d, reg, &raw);
    if (e == SENSE_OK) {
        *mv = ina3221_bus_mv(ina3221_code13(raw));
    }
    return e;
}

sense_err_t ina3221_read_flags(ina3221_t *d, uint16_t *mask_enable)
{
    if (d->ro) {
        return SENSE_BAD_ARG;   /* the read would clear the owner's flags */
    }
    return read_reg(d, INA3221_MASK_ENABLE, mask_enable);
}

sense_err_t ina3221_verify(ina3221_t *d, bool *lost)
{
    *lost = false;
    if (d->ro) {
        return SENSE_OK;        /* the owner sets the part up again */
    }
    for (unsigned k = 0; k < 2u; ++k) {
        uint16_t back = 0u;
        const sense_err_t e = read_reg(d, INA3221_CONFIG, &back);
        if (e != SENSE_OK || back == d->config) {
            return e;
        }
        if (back == 0xFFFFu) {
            break;      /* no part drives the bus: no second read */
        }
    }
    sense_part_lost(&d->part);
    *lost = true;
    return SENSE_OK;
}
