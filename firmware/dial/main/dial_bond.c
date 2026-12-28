/**
 * @file
 * @brief The Dial's bound panel from the store (dial_bond.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "dial_bond.h"

#include <string.h>

/** @brief The bound panel's record in NVS (non-volatile storage): namespace
 *         "dial", key "panel". */
static const ncore_rec_t k_bind = { "dial", "panel", NCORE_REC_BLOB,
                                    DIAL_BOND_LEN };
/** @brief Its mark: a panel was stored (ncore_kept_lookup()). */
static const ncore_rec_t k_mark = { "kept", "panel", NCORE_REC_U8, 0u };

/** @brief The highest address type stored: 1, random. */
#define TYPE_MAX 1u

dial_bond_t dial_bond_load(const ncore_store_t *s, uint8_t *out)
{
    switch (ncore_kept_lookup(s, &k_bind, &k_mark, out, DIAL_BOND_LEN)) {
    case NCORE_READ_NONE:
        return DIAL_BOND_NONE;
    case NCORE_READ_OK:
        return out[0] <= TYPE_MAX ? DIAL_BOND_PANEL : DIAL_BOND_UNREAD;
    case NCORE_READ_ERROR:
    default:
        return DIAL_BOND_UNREAD;
    }
}

bool dial_bond_store(const ncore_store_t *s, const uint8_t *v)
{
    return v != NULL ? ncore_kept_save(s, &k_bind, &k_mark, v, DIAL_BOND_LEN)
                     : ncore_kept_erase(s, &k_bind, &k_mark);
}

/** @brief Try what is owed. @param w the way @param s the store
 *  @return true when the store took it */
static bool try_it(dial_bond_way_t *w, const ncore_store_t *s)
{
    w->owed = !dial_bond_store(s, w->bind ? w->v : NULL);
    return !w->owed;
}

bool dial_bond_change(dial_bond_way_t *w, const ncore_store_t *s,
                      const uint8_t *v, uint32_t now_ms)
{
    w->bind = v != NULL;
    if (v != NULL) {
        memcpy(w->v, v, sizeof w->v);
    }
    ncore_again_start(&w->again, now_ms);
    return try_it(w, s);
}

bool dial_bond_step(dial_bond_way_t *w, const ncore_store_t *s,
                    uint32_t now_ms)
{
    return w->owed && ncore_again_due(&w->again, now_ms) && try_it(w, s);
}
