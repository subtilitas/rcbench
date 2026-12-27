/**
 * @file
 * @brief The one pico-sdk GPIO (general-purpose input/output) call iomcu.h
 *         makes, for a host suite that compiles the IOmcu's page files: the
 *         level of a pin, which the suite sets.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

/* The heartbeat line's level, set by the suite. */
extern bool pico_stub_gpio_level;

static inline bool gpio_get(unsigned pin)
{
    (void)pin;
    return pico_stub_gpio_level;
}
