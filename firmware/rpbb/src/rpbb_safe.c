/**
 * @file rpbb_safe.c
 * @brief Safe start of the rpbb pins (rpbb_safe.h), and the build-time
 *        check of the GPIO map against the pico-sdk.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_safe.h"

#include <stdint.h>

#include "hardware/gpio.h"
#include "hardware/regs/io_bank0.h"
#include "hardware/structs/sio.h"
#include "pico/runtime.h"

#include "rpbb_pins.h"

/// @cond RPBB_INTERNAL
/* Every function the map names exists on its GPIO in the SDK's
 * io_bank0.h: a name that does not is an undeclared identifier here and
 * stops the build.  The host suite holds the same map to the data
 * sheet's rules (test/host/test_rpbb_pins.c). */
#define RPBB_FSEL_CHECK_(name, gpio, fsel, role, arg)                      \
    _Static_assert(IO_BANK0_GPIO##gpio##_CTRL_FUNCSEL_VALUE_##fsel <=     \
                       IO_BANK0_GPIO0_CTRL_FUNCSEL_VALUE_NULL,             \
                   #name ": GPIO" #gpio " has " #fsel);
RPBB_PIN_TABLE(RPBB_FSEL_CHECK_)
/// @endcond

_Static_assert(RPBB_GPIO_COUNT == NUM_BANK0_GPIOS,
               "the map covers every GPIO of the RP2350B");

void rpbb_safe_pins(void)
{
    const uint64_t hi = RPBB_SAFE_OUT_HIGH;
    const uint64_t lo = RPBB_SAFE_OUT_LOW;
    const uint64_t in = RPBB_SAFE_INPUTS;
    const uint64_t out = hi | lo;

    /* levels first: a pad that turns to output drives its safe level */
    sio_hw->gpio_set = (uint32_t)hi;
    sio_hw->gpio_hi_set = (uint32_t)(hi >> 32);
    sio_hw->gpio_clr = (uint32_t)(lo | in);
    sio_hw->gpio_hi_clr = (uint32_t)((lo | in) >> 32);
    /* then directions */
    sio_hw->gpio_oe_set = (uint32_t)out;
    sio_hw->gpio_hi_oe_set = (uint32_t)(out >> 32);
    sio_hw->gpio_oe_clr = (uint32_t)in;
    sio_hw->gpio_hi_oe_clr = (uint32_t)(in >> 32);
    /* then pads and function: SIO, no pulls, isolation off */
    for (unsigned g = 0; g < RPBB_GPIO_COUNT; ++g) {
        if (((out | in) >> g) & 1u) {
            gpio_disable_pulls(g);
            gpio_set_function(g, GPIO_FUNC_SIO);
        }
    }
}

/// @cond RPBB_INTERNAL
PICO_RUNTIME_INIT_FUNC_HW(rpbb_safe_pins, "00110");
/// @endcond
