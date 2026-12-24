/**
 * @file tps55285_i2c.c
 * @brief Event adapter between an I2C target block that ACKs by itself
 *        and the TPS55285 target model (tps55285_i2c.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "tps55285_i2c.h"

#include <stddef.h>

/**
 * @brief Count one byte the block ACKed that a TPS55285 NACKs.
 * @param a the adapter; its count stops at UINT32_MAX
 */
static void count(tps55285_i2c_t *a)
{
    if (a->acked != UINT32_MAX)
        a->acked++;
}

/**
 * @brief Open a segment in direction @p read; count a refused START.
 * @param a    adapter
 * @param read true for a read segment
 * @return true when the model took the START
 */
static bool open_segment(tps55285_i2c_t *a, bool read)
{
    a->open = true;
    a->reading = read;
    a->restarted = false;
    return tps55285_target_start(a->t, read);
}

void tps55285_i2c_init(tps55285_i2c_t *a, tps55285_target_t *t)
{
    if (a == NULL)
        return;
    a->t = t;
    a->open = false;
    a->reading = false;
    a->restarted = false;
    a->acked = 0u;
}

void tps55285_i2c_rx(tps55285_i2c_t *a, uint8_t byte, bool first)
{
    if (a == NULL)
        return;
    /* A refused write START needs no count of its own: the byte after it
     * is refused as well and counted below. */
    if (first || !a->open || a->reading)
        (void)open_segment(a, false);
    if (!tps55285_target_write(a->t, byte))
        count(a);
}

uint8_t tps55285_i2c_tx(tps55285_i2c_t *a)
{
    if (a == NULL)
        return 0xFFu;
    if ((!a->open || !a->reading || a->restarted) && !open_segment(a, true))
        count(a);
    return tps55285_target_read(a->t);
}

void tps55285_i2c_restart(tps55285_i2c_t *a)
{
    if (a == NULL)
        return;
    a->restarted = true;
}

void tps55285_i2c_stop(tps55285_i2c_t *a)
{
    if (a == NULL)
        return;
    if (a->open)
        tps55285_target_stop(a->t);
    a->open = false;
    a->reading = false;
    a->restarted = false;
}

void tps55285_i2c_bus_stop(tps55285_i2c_t *units, unsigned n,
                           tps55285_i2c_drain_fn drain, void *ctx)
{
    if (units == NULL)
        return;
    if (drain != NULL) {
        for (unsigned i = 0; i < n; ++i)
            drain(i, ctx);
    }
    for (unsigned i = 0; i < n; ++i)
        tps55285_i2c_stop(&units[i]);
}

void tps55285_i2c_abort(tps55285_i2c_t *a)
{
    tps55285_i2c_stop(a);
}
