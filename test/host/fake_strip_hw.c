/**
 * @file
 * @brief A recording fake of the LED strip's hardware (fake_strip_hw.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "fake_strip_hw.h"

#include <string.h>

#include "node_strip_hw.h"

fake_strip_t fake_strip;

void fake_strip_clear(void)
{
    memset(&fake_strip, 0, sizeof fake_strip);
}

bool strip_hw_init(void)
{
    if (fake_strip.fail_init) {
        return false;
    }
    ++fake_strip.inits;
    fake_strip.on = true;
    return true;
}

bool strip_hw_send(const uint8_t *grb, size_t len)
{
    if (!fake_strip.on || fake_strip.fail_send) {
        return false;
    }
    if (len != LS_FRAME_BYTES) {
        ++fake_strip.bad_len;
        return false;
    }
    memcpy(fake_strip.last, grb, LS_FRAME_BYTES);
    fake_strip.last_ua = ls_estimate_ua(grb, LS_N);
    if (fake_strip.last_ua > fake_strip.max_ua) {
        fake_strip.max_ua = fake_strip.last_ua;
    }
    ++fake_strip.sent;
    return true;
}

void strip_hw_stop(void)
{
    ++fake_strip.stops;
    fake_strip.on = false;
}

bool strip_hw_flush(void)
{
    ++fake_strip.flushes;
    if (!fake_strip.on || fake_strip.fail_flush) {
        return false;
    }
    fake_strip.flushed_dark = true;
    for (size_t i = 0; i < LS_FRAME_BYTES; ++i) {
        if (fake_strip.last[i] != 0u) {
            fake_strip.flushed_dark = false;
        }
    }
    return true;
}
