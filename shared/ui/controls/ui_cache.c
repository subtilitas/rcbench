/**
 * @file
 * @brief What is drawn; see ui_cache.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "ui_cache.h"

/**
 * @brief A framebuffer's bit.
 * @param buffer_index The framebuffer.
 * @return Its bit; 0 for one outside.
 */
static uint8_t bit_of(int buffer_index)
{
    return (buffer_index >= 0 && buffer_index < UI_CACHE_BUFFERS)
               ? (uint8_t)(1u << buffer_index) : 0u;
}

void ui_cache_forget(ui_cache_t *k)
{
    k->mask = 0u;
}

bool ui_cache_key(ui_cache_t *k, uint32_t key)
{
    if (key == k->key) {
        return false;
    }
    k->key = key;
    ui_cache_forget(k);
    return true;
}

bool ui_cache_holds(const ui_cache_t *k, int buffer_index)
{
    return (k->mask & bit_of(buffer_index)) != 0u;
}

void ui_cache_drew(ui_cache_t *k, int buffer_index, bool moving)
{
    if (moving) {
        ui_cache_forget(k);
    } else {
        k->mask |= bit_of(buffer_index);
    }
}
