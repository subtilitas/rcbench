/**
 * @file
 * @brief The pico-sdk spin lock firmware/iomcu/src/sense_i2c.c takes for the
 *         shared bus's slot (SENSE_I2C_SHARED), for test_sense_i2c_share: one
 *         thread plays both cores, so the lock only counts its takes and checks
 *         that every take is given back before the next.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef volatile uint32_t spin_lock_t;
typedef unsigned int uint;

extern spin_lock_t fake_spin_lock;
extern unsigned fake_spin_takes;
extern bool fake_spin_held;
extern bool fake_spin_nested;

static inline int spin_lock_claim_unused(bool required)
{
    (void)required;
    return 0;
}

static inline spin_lock_t *spin_lock_instance(uint n)
{
    (void)n;
    return &fake_spin_lock;
}

static inline uint32_t spin_lock_blocking(spin_lock_t *l)
{
    (void)l;
    if (fake_spin_held) {
        fake_spin_nested = true;
    }
    fake_spin_held = true;
    fake_spin_takes++;
    return 0u;
}

static inline void spin_unlock(spin_lock_t *l, uint32_t irq)
{
    (void)l;
    (void)irq;
    fake_spin_held = false;
}
