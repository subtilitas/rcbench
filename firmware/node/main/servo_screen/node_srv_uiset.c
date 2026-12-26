/**
 * @file node_srv_uiset.c
 * @brief The servo node's own screen settings (node_srv_uiset.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_uiset.h"

/** @brief The stored language, an nss_lang_set_t. */
static const ncore_rec_t k_lang = { "srvui", "lang", NCORE_REC_U8, 0u };
/** @brief The stored brightness in percent. */
static const ncore_rec_t k_bright = { "srvui", "bright", NCORE_REC_U8, 0u };

bool nsu_bright_ok(uint8_t pct)
{
    return pct >= NSU_BRIGHT_MIN && pct <= NSU_BRIGHT_MAX && pct % NSU_BRIGHT_STEP == 0u;
}

uint8_t nsu_bright_step(uint8_t pct, bool up)
{
    const unsigned p = nsu_bright_ok(pct) ? pct : NSU_BRIGHT_MAX;
    if (up) {
        return (uint8_t)(p >= NSU_BRIGHT_MAX ? NSU_BRIGHT_MAX : p + NSU_BRIGHT_STEP);
    }
    return (uint8_t)(p <= NSU_BRIGHT_MIN ? NSU_BRIGHT_MIN : p - NSU_BRIGHT_STEP);
}

void nsu_load(const ncore_store_t *s, nsu_t *u)
{
    uint8_t v = 0u;
    u->lang_set = ncore_load(s, &k_lang, &v, sizeof v) && v < NSS_LANG_COUNT
                  ? v : (uint8_t)NSS_LANG_PANEL;
    v = 0u;
    u->bright = ncore_load(s, &k_bright, &v, sizeof v) && nsu_bright_ok(v)
                ? v : (uint8_t)NSU_BRIGHT_MAX;
}

bool nsu_save_lang(const ncore_store_t *s, uint8_t set)
{
    return set < NSS_LANG_COUNT && ncore_save(s, &k_lang, &set, sizeof set);
}

bool nsu_save_bright(const ncore_store_t *s, uint8_t pct)
{
    return nsu_bright_ok(pct) && ncore_save(s, &k_bright, &pct, sizeof pct);
}
