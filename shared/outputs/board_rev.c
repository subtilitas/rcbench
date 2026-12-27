/**
 * @file
 * @brief The BOARD page's rules on the IOmcu.  See board_rev.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "board_rev.h"

#include <stddef.h>
#include <string.h>

#include "link_msg.h"
#include "link_pages_board.h"
#include "link_pages_sense_map.h"
#include "out_bind.h"
#include "rbmod_order.h"

_Static_assert(LINK_BR_V1 == OUTBIND_RBMOD_V1
                   && LINK_BR_V2 == OUTBIND_RBMOD_V2,
               "the page's numbers are the board table's");

uint8_t board_rev_judge(uint8_t off, uint8_t n, const uint16_t *in,
                        uint8_t rev, bool busy)
{
    if (in == NULL || (unsigned)off + n > (unsigned)LINK_BR_COUNT) {
        return LINK_NACK_BAD_RANGE;
    }
    if (n == 0u) {
        return 0u;
    }
    if (in[0] != LINK_BR_V1 && in[0] != LINK_BR_V2) {
        return LINK_NACK_BAD_VALUE;
    }
    return (in[0] != rev && busy) ? LINK_NACK_BUSY : 0u;
}

void board_rev_prog(const uint16_t *was, uint8_t from, uint8_t to,
                    uint16_t *out)
{
    if (was == NULL || out == NULL) {
        return;
    }
    const outbind_roles_t *r = outbind_rbmod_roles_of(to);
    for (unsigned port = 0; port < LINK_PG_PORTS_MAX; ++port) {
        const unsigned now = rbmod_order_port(port, from, to);
        uint16_t *p = &out[(size_t)now * LINK_PG_STRIDE];
        memcpy(p, &was[LINK_PG_REG(port, 0u)],
               sizeof(uint16_t) * LINK_PG_STRIDE);
        p[LINK_PG_PIN] = r->prog[now];
        out[LINK_PG_FUNC(port) - LINK_PG_PORT0] = LINK_PG_FN_NONE;
    }
}

bool board_rev_watches(uint16_t *map, uint8_t from, uint8_t to)
{
    bool moved = false;
    for (unsigned c = 0; map != NULL && c < LINK_SM_CHANNELS; ++c) {
        uint16_t *w = &map[LINK_SM_WATCH(c)];
        if (*w < LINK_SM_WATCH_PORT(0u) || *w > LINK_SM_WATCH_PORT(3u)) {
            continue;
        }
        const uint16_t now = (uint16_t)LINK_SM_WATCH_PORT(
            rbmod_order_port(*w - LINK_SM_WATCH_PORT(0u), from, to));
        moved = moved || now != *w;
        *w = now;
    }
    return moved;
}
