/**
 * @file
 * @brief The RECEIVER screen's cancellation watermark; see rx_cancel.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "rx_cancel.h"

#include <stdatomic.h>

/** @brief The newest stamp posted. */
static atomic_uint s_newest;
/** @brief The highest stamp cancelled. */
static atomic_uint s_upto;

/**
 * @brief Raise an atomic to @p v and never lower it.
 * @param a The number.
 * @param v The value.
 */
static void raise_to(atomic_uint *a, uint32_t v)
{
    uint32_t cur = atomic_load(a);

    while (cur < v) {
        if (atomic_compare_exchange_weak(a, &cur, v)) {
            break;
        }
    }
}

void rx_cancel_posted(uint32_t ask)
{
    raise_to(&s_newest, ask);
}

void rx_cancel_end(void)
{
    raise_to(&s_upto, atomic_load(&s_newest));
}

uint32_t rx_cancel_upto(void)
{
    return atomic_load(&s_upto);
}

bool rx_cancelled(uint32_t ask)
{
    return ask != 0u && ask <= atomic_load(&s_upto);
}

void rx_cancel_reset(void)
{
    atomic_store(&s_newest, 0u);
    atomic_store(&s_upto, 0u);
}
