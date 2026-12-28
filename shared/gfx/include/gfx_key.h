/**
 * @file
 * @brief The key of what a buffer holds: a 32-bit FNV-1a hash
 *        (Fowler-Noll-Vo) over the values a drawing follows.
 *
 * A screen keeps the key of its last drawing for each framebuffer and draws
 * again when the key of what it would draw differs.  A key starts at
 * GFX_KEY_SEED and takes one value after the other; the order counts.  Two
 * different drawings share a key with a chance of 1 in 2^32.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_GFX_KEY_H
#define RCBENCH_GFX_KEY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A key before its first value: FNV-1a's offset basis. */
#define GFX_KEY_SEED 2166136261u

/**
 * @brief One 32-bit value, taken whole in one step.
 * @param key The key so far.
 * @param v   The value.
 * @return The key with the value.
 */
static inline uint32_t gfx_key_word(uint32_t key, uint32_t v)
{
    return (key ^ v) * 16777619u;
}

/**
 * @brief @p n 32-bit values, each as gfx_key_word().
 * @param key The key so far.
 * @param v   The values.
 * @param n   How many.
 * @return The key with the values.
 */
uint32_t gfx_key_words(uint32_t key, const uint32_t *v, size_t n);

/**
 * @brief @p n bytes, one step each.
 * @param key The key so far.
 * @param p   The bytes.
 * @param n   How many.
 * @return The key with the bytes.
 */
uint32_t gfx_key_bytes(uint32_t key, const void *p, size_t n);

/**
 * @brief The bytes of a text without its NUL; "ab" then "c" is "abc".
 * @param key The key so far.
 * @param s   The text; NULL has no bytes.
 * @return The key with the text.
 */
uint32_t gfx_key_text(uint32_t key, const char *s);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_GFX_KEY_H */
