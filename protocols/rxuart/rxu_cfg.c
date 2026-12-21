/**
 * @file rxu_cfg.c
 * @brief The line formats and the divider of the receiver line; see
 *        rxu_cfg.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxu_cfg.h"

#include <stddef.h>

/** @brief The table, in rxu_bus_t order. */
static const rxu_cfg_t k_cfg[RXU_BUS_COUNT] = {
    [RXU_BUS_SBUS]       = { 100000u, true,  true,  false, 12u, false },
    [RXU_BUS_IBUS]       = { 115200u, false, false, true,  10u, false },
    [RXU_BUS_SUMD]       = { 115200u, false, false, true,  10u, false },
    [RXU_BUS_CRSF]       = { 416666u, false, false, true,  10u, false },
    [RXU_BUS_SRXL2]      = { 115200u, false, false, true,  10u, false },
    [RXU_BUS_EXBUS]      = { 125000u, false, false, true,  10u, false },
    [RXU_BUS_EXBUS_FAST] = { 250000u, false, false, true,  10u, false },
    [RXU_BUS_PPM]        = { 0u,      false, false, true,  0u,  true  },
};

const rxu_cfg_t *rxu_cfg_get(unsigned bus)
{
    return bus < (unsigned)RXU_BUS_COUNT ? &k_cfg[bus] : NULL;
}

uint32_t rxu_char_us(const rxu_cfg_t *cfg)
{
    if (cfg == NULL || cfg->baud == 0u) {
        return 0u;
    }
    return (uint32_t)(((uint64_t)cfg->char_bits * 1000000u + cfg->baud - 1u)
                      / cfg->baud);
}

uint32_t rxu_gap_us(const rxu_cfg_t *cfg)
{
    if (cfg != NULL && cfg->edge) {
        return RXU_EDGE_GAP_US;
    }
    return RXU_GAP_CHARS * rxu_char_us(cfg);
}

bool rxu_clock(uint32_t sys_hz, uint32_t baud, rxu_clock_t *out)
{
    uint64_t den;
    uint64_t want;
    uint64_t got;
    uint64_t div256;
    uint64_t err;
    uint32_t ppm;

    if (out == NULL || sys_hz == 0u || baud == 0u) {
        return false;
    }
    den = (uint64_t)baud * RXU_CYCLES_PER_BIT;
    want = (uint64_t)sys_hz * 256u;
    div256 = (want + den / 2u) / den;
    got = div256 * den;
    err = got > want ? got - want : want - got;
    ppm = (uint32_t)((err * 1000000u + want - 1u) / want);
    if (div256 < (uint64_t)RXU_MIN_DIV * 256u || ppm > RXU_MAX_ERROR_PPM) {
        return false;
    }
    out->sys_hz = sys_hz;
    out->baud = baud;
    out->div256 = (uint32_t)div256;
    out->err_ppm = ppm;
    return true;
}

uint32_t rxu_bit_ns(const rxu_clock_t *clock)
{
    if (clock == NULL || clock->sys_hz == 0u) {
        return 0u;
    }
    /* RXU_CYCLES_PER_BIT cycles of div256 / 256 system clock cycles each. */
    return (uint32_t)(((uint64_t)clock->div256
                       * (RXU_CYCLES_PER_BIT * 1000000000ull / 256u)
                       + clock->sys_hz / 2u) / clock->sys_hz);
}
