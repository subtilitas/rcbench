/**
 * @file rpbb_host.c
 * @brief The two TPS55285 targets on the host bus (rpbb_host.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_host.h"

#include <stddef.h>

#include "rpbb_pins.h"
#include "tps55285_i2c_rp2350.h"

/** @brief The register models: converter 1, converter 2. */
static tps55285_target_t s_model[RPBB_HOST_CONVERTERS];

/** @brief Pins and address of one converter's target. */
typedef struct {
    uint8_t sda;  /**< SDA GPIO */
    uint8_t scl;  /**< SCL GPIO */
    uint8_t addr; /**< 7-bit target address */
} bus_t;

/** @brief Pins and address of each converter's target. */
static const bus_t k_bus[RPBB_HOST_CONVERTERS] = {
    {RPBB_GPIO_SDA0, RPBB_GPIO_SCL0, RPBB_ADDR_CONV1},
    {RPBB_GPIO_SDA1, RPBB_GPIO_SCL1, RPBB_ADDR_CONV2},
};

bool rpbb_host_start(bool watchdog_reset)
{
    const tps55285_start_t start =
        watchdog_reset ? TPS55285_START_OTHER : TPS55285_START_POWER_ON;
    bool ok = true;
    for (unsigned k = 0; k < RPBB_HOST_CONVERTERS; ++k) {
        tps55285_target_init(&s_model[k], false, start);
        ok = tps55285_i2c_rp2350_open(k_bus[k].sda, k_bus[k].scl,
                                      k_bus[k].addr, &s_model[k]) ==
                 TPS55285_I2C_OK &&
             ok;
    }
    return ok;
}

const tps55285_target_t *rpbb_host_model(unsigned k)
{
    return k < RPBB_HOST_CONVERTERS ? &s_model[k] : NULL;
}

tps55285_target_t *rpbb_host_model_rw(unsigned k)
{
    return k < RPBB_HOST_CONVERTERS ? &s_model[k] : NULL;
}

void rpbb_host_listen(unsigned k, bool on)
{
    /* I2C0 serves converter 1, I2C1 converter 2 (test_rpbb_pins) */
    if (k < RPBB_HOST_CONVERTERS) {
        tps55285_i2c_rp2350_listen(k, on);
    }
}

uint32_t rpbb_host_acked(unsigned k)
{
    /* I2C0 serves converter 1, I2C1 converter 2 (test_rpbb_pins) */
    return k < RPBB_HOST_CONVERTERS ? tps55285_i2c_rp2350_acked(k) : 0u;
}
