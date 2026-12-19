/**
 * @file
 * @brief The SBUS_CTL page.
 *
 * See sbus_page.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sbus_page.h"

#include <stddef.h>

#include "sbus.h"

void sbus_page_init(sbus_page_t *p)
{
    if (p != NULL) {
        p->flags = 0u;
    }
}

void sbus_page_read(const sbus_page_t *p, uint16_t frames, uint16_t not_sent,
                    uint8_t off, uint8_t n, uint16_t *out)
{
    if (p == NULL || out == NULL
        || (unsigned)off + (unsigned)n > (unsigned)LINK_SB_COUNT) {
        return;
    }
    const uint16_t all[LINK_SB_COUNT] = {
        [LINK_SB_FLAGS]   = p->flags,
        [LINK_SB_FRAMES]  = frames,
        [LINK_SB_NOT_SENT] = not_sent,
    };
    for (uint8_t i = 0; i < n; ++i) {
        out[i] = all[off + i];
    }
}

uint8_t sbus_page_write(sbus_page_t *p, uint8_t off, uint8_t n,
                        const uint16_t *in)
{
    if (p == NULL || in == NULL
        || (unsigned)off + (unsigned)n > (unsigned)LINK_SB_COUNT) {
        return (uint8_t)LINK_NACK_BAD_RANGE;
    }
    if ((unsigned)off + (unsigned)n > LINK_SB_W_COUNT) {
        return (uint8_t)LINK_NACK_READ_ONLY;
    }
    if (n == 0u) {
        return 0u;
    }
    /* off is 0 and n is 1 here: the flags are the one register. */
    if ((in[0] & ~(uint16_t)LINK_SB_F_ALL) != 0u) {
        return (uint8_t)LINK_NACK_BAD_VALUE;
    }
    p->flags = in[0];
    return 0u;
}

uint8_t sbus_page_flag_byte(const sbus_page_t *p)
{
    if (p == NULL) {
        return 0u;
    }
    return (uint8_t)(((p->flags & LINK_SB_F_CH17) != 0u ? SBUS_FLAG_CH17 : 0u)
                     | ((p->flags & LINK_SB_F_CH18) != 0u ? SBUS_FLAG_CH18
                                                           : 0u));
}
