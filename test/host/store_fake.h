/**
 * @file
 * @brief A settings store in RAM for the suites of values that have a mark
 *         (ncore_kept_lookup()): several records, each of them lost or
 *         unreadable on demand, and a power cut between two changes.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "ncore_store.h"

/** @brief One record. */
typedef struct {
    const char  *ns;     /**< its namespace */
    const char  *key;    /**< its key */
    uint8_t      v[8];   /**< its bytes */
    ncore_read_t got;    /**< what a read answers */
} sf_rec_t;

/** @brief The store. */
static struct {
    sf_rec_t r[10];      /**< the records, in the order they came */
    unsigned n;          /**< how many */
    unsigned changes;    /**< writes and erases taken */
    unsigned power;      /**< changes left before the power goes */
} g_sf;

/** @brief Empty the store, the power on. */
static inline void sf_reset(void)
{
    memset(&g_sf, 0, sizeof g_sf);
    g_sf.power = 1000u;
}

/** @brief A record, made with nothing stored when it is new.
 *  @param ns its namespace @param key its key @return it */
static inline sf_rec_t *sf(const char *ns, const char *key)
{
    unsigned i = 0u;
    while (i < g_sf.n && (strcmp(g_sf.r[i].ns, ns) != 0
                          || strcmp(g_sf.r[i].key, key) != 0)) {
        ++i;
    }
    if (i == g_sf.n) {
        g_sf.r[i] = (sf_rec_t){ .ns = ns, .key = key, .got = NCORE_READ_NONE };
        ++g_sf.n;
    }
    return &g_sf.r[i];
}

/** @brief Whether a change is taken: not once the power is gone.
 *  @return true when it is */
static inline bool sf_change(void)
{
    if (g_sf.power == 0u) {
        return false;
    }
    --g_sf.power;
    ++g_sf.changes;
    return true;
}

/** @brief ncore_store_t's get. @param ctx unused @param r the record
 *  @param buf the bytes, with an error too: not to be used @param n their count
 *  @return NCORE_READ_* */
static inline ncore_read_t sf_get(void *ctx, const ncore_rec_t *r, void *buf,
                                  size_t n)
{
    (void)ctx;
    const sf_rec_t *f = sf(r->ns, r->key);
    memcpy(buf, f->v, n);
    return f->got;
}

/** @brief ncore_store_t's set. @param ctx unused @param r the record
 *  @param buf the bytes @param n their count @return sf_change() */
static inline bool sf_set(void *ctx, const ncore_rec_t *r, const void *buf,
                          size_t n)
{
    (void)ctx;
    if (!sf_change()) {
        return false;
    }
    sf_rec_t *f = sf(r->ns, r->key);
    memcpy(f->v, buf, n);
    f->got = NCORE_READ_OK;
    return true;
}

/** @brief ncore_store_t's erase. @param ctx unused @param r the record
 *  @return sf_change() */
static inline bool sf_erase(void *ctx, const ncore_rec_t *r)
{
    (void)ctx;
    if (!sf_change()) {
        return false;
    }
    sf(r->ns, r->key)->got = NCORE_READ_NONE;
    return true;
}

/** @brief The store as a backend. */
static const ncore_store_t k_sf = { sf_get, sf_set, sf_erase, NULL };
