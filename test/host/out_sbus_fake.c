/**
 * @file
 * @brief A fake of the S.BUS pin driver, see out_sbus_fake.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "out_sbus_fake.h"

#include <string.h>

#include "out_sbus.h"

out_sbus_fake_t g_out_sbus;

bool out_sbus_bind(uint8_t pin)
{
    ++g_out_sbus.binds;
    g_out_sbus.pin = pin;
    return !g_out_sbus.refuse_bind;
}

void out_sbus_release(uint8_t pin)
{
    ++g_out_sbus.releases;
    g_out_sbus.pin = pin;
}

bool out_sbus_send(uint8_t pin, const uint8_t *frame)
{
    ++g_out_sbus.sends;
    g_out_sbus.pin = pin;
    memcpy(g_out_sbus.frame, frame, SBUS_FRAME_BYTES);
    return !g_out_sbus.refuse_send;
}

bool out_sbus_busy(uint8_t pin)
{
    (void)pin;
    return false;
}
