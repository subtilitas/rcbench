/**
 * @file
 * @brief Whether the output store's flash took what was written.
 *
 * See out_store_verify.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "out_store_verify.h"

#include <string.h>

out_store_read_t out_store_verify(const uint8_t *want, const uint8_t *got,
                                  size_t n)
{
    if (memcmp(want, got, n) == 0) {
        return OUT_STORE_READ_GOOD;
    }
    /* One value throughout, and that 0xFF or 0x00. */
    const uint8_t first = got[0];
    if (first != 0xFFu && first != 0x00u) {
        return OUT_STORE_READ_WRONG;
    }
    for (size_t i = 1u; i < n; ++i) {
        if (got[i] != first) {
            return OUT_STORE_READ_WRONG;
        }
    }
    return OUT_STORE_READ_NOTHING;
}

bool out_store_erased(const uint8_t *got, size_t n)
{
    /* A word at a time: each uncached read is a transfer of its own on the
     * flash's bus, and a sector is 4096 bytes. */
    for (size_t i = 0u; i + 4u <= n; i += 4u) {
        uint32_t w;
        memcpy(&w, got + i, sizeof(w));
        if (w != 0xFFFFFFFFu) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Uses one attempt up.
 *
 * @param s  The state.
 * @return OUT_STORE_SAVE_AGAIN, or OUT_STORE_SAVE_FAILED for the last one.
 */
static out_store_verdict_t one_lost(out_store_save_t *s)
{
    ++s->tries;
    if (s->tries < OUT_STORE_TRIES) {
        return OUT_STORE_SAVE_AGAIN;
    }
    s->tries  = 0u;
    s->failed = true;
    return OUT_STORE_SAVE_FAILED;
}

void out_store_save_asked(out_store_save_t *s)
{
    s->tries = 0u;
}

void out_store_save_kept(out_store_save_t *s)
{
    s->tries  = 0u;
    s->failed = false;
}

out_store_verdict_t out_store_save_wrote(out_store_save_t *s,
                                         out_store_read_t read)
{
    if (read != OUT_STORE_READ_GOOD) {
        return one_lost(s);
    }
    out_store_save_kept(s);
    return OUT_STORE_SAVE_DONE;
}

out_store_verdict_t out_store_save_erased(out_store_save_t *s, bool erased)
{
    return erased ? OUT_STORE_SAVE_AGAIN : one_lost(s);
}
