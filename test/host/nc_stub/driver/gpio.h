/* A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 * SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>
#define GPIO_MODE_OUTPUT 2
typedef struct {
    uint64_t pin_bit_mask;
    int      mode;
} gpio_config_t;
int gpio_config(const gpio_config_t *c);
int gpio_set_level(int pin, uint32_t level);
