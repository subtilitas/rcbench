/**
 * @file ncore_role.c
 * @brief The node core's role rules (ncore_role.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "ncore_role.h"

#include <stddef.h>

bool ncore_role_offered(const ncore_role_image_t *img, uint8_t role)
{
    return img != NULL && role >= 1u && role <= NCORE_ROLE_MAX
           && (img->offered & NCORE_ROLE_BIT(role)) != 0u;
}

uint8_t ncore_role_pick(const ncore_role_image_t *img, uint8_t stored)
{
    if (img == NULL) {
        return 0u;
    }
    return ncore_role_offered(img, stored) ? stored : img->def;
}

ncore_role_change_t ncore_role_change(const ncore_role_image_t *img,
                                      uint8_t cur, uint8_t want,
                                      uint8_t holds)
{
    if (!ncore_role_offered(img, want)) {
        return NCORE_ROLE_REFUSED;
    }
    if (want == cur) {
        return NCORE_ROLE_SAME;
    }
    if ((holds & NCORE_HOLD_UPDATE) != 0u) {
        return NCORE_ROLE_UPDATING;
    }
    return holds != 0u ? NCORE_ROLE_BUSY : NCORE_ROLE_TAKE;
}

bool ncore_role_taken(ncore_role_change_t c)
{
    return c == NCORE_ROLE_TAKE;
}

unsigned ncore_role_count(const ncore_role_image_t *img)
{
    unsigned n = 0u;
    for (uint8_t r = 1u; r <= NCORE_ROLE_MAX; ++r) {
        if (ncore_role_offered(img, r)) {
            ++n;
        }
    }
    return n;
}
