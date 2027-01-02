/**
 * @file
 * @brief The records of the node's own settings (node_recs.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_recs.h"

/** @brief Each key's record: namespace, key, kind, in nst_key_t's order. */
static const ncore_rec_t k_rec[NST_K_COUNT] = {
    [NST_K_NAME]   = { "node", "name", NCORE_REC_STR, RCNODE_UNAME_MAX },
    [NST_K_I228]   = { "node", "i228", NCORE_REC_U8, 0u },
    [NST_K_SHUNT]  = { "pwr", "shunt_uohm", NCORE_REC_U16, 0u },
    [NST_K_AGREED] = { "node", "shunt_agr", NCORE_REC_U16, 0u },
    [NST_K_LANG]   = { "node", "lang", NCORE_REC_U8, 0u },
    [NST_K_RANGE]  = { "node", "range", NCORE_REC_U8, 0u },
    [NST_K_SCREEN] = { "node", "screen", NCORE_REC_U8, 0u },
    [NST_K_LIGHT]  = { "node", "light", NCORE_REC_U8, 0u },
    [NST_K_FRONT]  = { "node", "front", NCORE_REC_U16, 0u },
};

/** @brief The address setting's mark. */
static const ncore_rec_t k_mark_i228 = { "kept", "i228", NCORE_REC_U8, 0u };
/** @brief The voltage factor's and the direction's mark. */
static const ncore_rec_t k_mark_front = { "kept", "front", NCORE_REC_U8, 0u };

/** @brief The mark of a key whose lost record is no default.
 *  @param k The key.  @return The mark, NULL for a key without one. */
static const ncore_rec_t *mark_of(nst_key_t k)
{
    return k == NST_K_I228    ? &k_mark_i228
           : k == NST_K_FRONT ? &k_mark_front
                              : NULL;
}

ncore_read_t nrec_load(const ncore_store_t *s, nst_key_t k, void *buf, size_t n)
{
    if ((unsigned)k >= NST_K_COUNT) {
        return NCORE_READ_ERROR;
    }
    const ncore_rec_t *m = mark_of(k);
    return m != NULL
               ? ncore_kept_lookup(s, &k_rec[k], m, buf, n)
               : ncore_lookup(s, &k_rec[k], buf, n);
}

bool nrec_save(const ncore_store_t *s, nst_key_t k, const void *buf, size_t n)
{
    if ((unsigned)k >= NST_K_COUNT) {
        return false;
    }
    const ncore_rec_t *m = mark_of(k);
    return m != NULL
               ? ncore_kept_save(s, &k_rec[k], m, buf, n)
               : ncore_save(s, &k_rec[k], buf, n);
}
