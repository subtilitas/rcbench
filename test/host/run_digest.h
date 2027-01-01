/**
 * @file
 * @brief A digest of what a run asked for, step by step, for the suites
 *        that hold an engine to the outputs it gave before a change: FNV-1a
 *        over the rig's values, and a small random generator with a seed.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/** @brief The digest's start. */
#define DIGEST_START 2166136261u

/** @brief One value more.  @param h the digest  @param v the value
 *  @return the digest with it */
static inline uint32_t digest_add(uint32_t h, uint32_t v)
{
    for (int i = 0; i < 4; ++i) {
        h = (h ^ (v & 0xFFu)) * 16777619u;
        v >>= 8;
    }
    return h;
}

/** @brief A text more.  @param h the digest  @param s the text
 *  @return the digest with it */
static inline uint32_t digest_text(uint32_t h, const char *s)
{
    for (; *s != '\0'; ++s) {
        h = (h ^ (uint8_t)*s) * 16777619u;
    }
    return h;
}

/** @brief A run's CSV more, without what an aborted run's last row says ended
 *         it: `end=` to the line's end, and the `&` before it; and without
 *         the linkage check's pair.  The digests are from before those keys.
 *  @param h the digest  @param s the CSV  @return the digest with it */
static inline uint32_t digest_csv(uint32_t h, const char *s)
{
    while (*s != '\0') {
        const size_t amp = *s == '&' ? 1u : 0u;
        if (strncmp(s + amp, "end=", 4u) == 0) {
            s += strcspn(s, "\n");
            continue;
        }
        if (strncmp(s + amp, "linkage=", 8u) == 0) {
            s += amp + strcspn(s + amp, "&\n");
            continue;
        }
        h = (h ^ (uint8_t)*s++) * 16777619u;
    }
    return h;
}

/** @brief The generator's state. */
static uint32_t digest_seed;

/** @brief A random number.  @param n one past the largest
 *  @return 0 to n - 1 */
static inline uint32_t digest_rnd(uint32_t n)
{
    digest_seed = digest_seed * 1664525u + 1013904223u;
    return (digest_seed >> 8) % n;
}
