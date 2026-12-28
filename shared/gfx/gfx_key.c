/**
 * @file
 * @brief The key of what a buffer holds (gfx_key.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "gfx_key.h"

#include <string.h>

uint32_t gfx_key_words(uint32_t key, const uint32_t *v, size_t n)
{
    for (size_t i = 0u; i < n; ++i) {
        key = gfx_key_word(key, v[i]);
    }
    return key;
}

uint32_t gfx_key_bytes(uint32_t key, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    for (size_t i = 0u; i < n; ++i) {
        key = gfx_key_word(key, b[i]);
    }
    return key;
}

uint32_t gfx_key_text(uint32_t key, const char *s)
{
    return (s != NULL) ? gfx_key_bytes(key, s, strlen(s)) : key;
}
