/**
 * @file
 * @brief The rbmod carrier's kept order moved to its connector positions.
 *        See rbmod_order.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "rbmod_order.h"

#include <string.h>

#include "link_pages_sense_map.h"
#include "prog_port.h"

/** @brief The carrier's outputs as they rendered before 4.48, by GPIO. */
static const uint8_t k_old_out[4] = { 2u, 4u, 5u, 1u };

/** @brief A slot read off the page. */
typedef struct {
    uint16_t regs[LINK_OS_STRIDE];  /**< its registers           */
    uint8_t  cell;                  /**< its pin's cell          */
} slot_t;

/**
 * @brief The cell of @p gpio on @p board.
 * @param board the board
 * @param gpio the pin
 * @return the cell, or RBMOD_ORDER_NONE for a pin that is none
 */
static uint8_t cell_of(uint16_t board, uint16_t gpio)
{
    if (gpio > 0xFFu) {
        return RBMOD_ORDER_NONE;
    }
    const uint8_t i = outbind_index_of(board, (uint8_t)gpio);
    const uint8_t cells = outbind_cell_count(board);
    for (uint8_t c = 0; c < cells; ++c) {
        if (outbind_cell_index(board, c) == i) {
            return c;
        }
    }
    return RBMOD_ORDER_NONE;
}

/**
 * @brief Every channel to itself.
 * @param map the map
 */
static void identity(uint8_t map[LINK_OUT_CHANNELS])
{
    for (uint8_t c = 0; c < LINK_OUT_CHANNELS; ++c) {
        map[c] = c;
    }
}

/**
 * @brief Reads the page's bound slots, sorted by cell.
 * @param board the board
 * @param slots the page
 * @param got takes them, in cell order
 * @return how many, or -1 for a page no binding renders
 */
static int read_slots(uint16_t board, const uint16_t *slots,
                      slot_t got[LINK_OUT_SLOTS])
{
    int n = 0;
    unsigned next = 0u;
    bool ended = false;
    for (unsigned k = 0; k < LINK_OUT_SLOTS; ++k) {
        const uint16_t *r = &slots[(size_t)k * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE) {
            ended = true;
            continue;
        }
        const uint8_t cell = cell_of(board, r[LINK_OS_PIN]);
        const uint8_t count = LINK_OS_CHANNELS(r[LINK_OS_RANGE]);
        if (ended || cell == RBMOD_ORDER_NONE || count == 0u
            || LINK_OS_FIRST(r[LINK_OS_RANGE]) != next
            || next + count > LINK_OUT_CHANNELS) {
            return -1;
        }
        next += count;
        /* Insert by cell; one cell twice is no binding. */
        int at = n;
        while (at > 0 && got[at - 1].cell > cell) {
            got[at] = got[at - 1];
            --at;
        }
        if (at > 0 && got[at - 1].cell == cell) {
            return -1;
        }
        memcpy(got[at].regs, r, sizeof(got[at].regs));
        got[at].cell = cell;
        ++n;
    }
    return n;
}

bool rbmod_order_slots(uint16_t board, uint16_t *slots, uint16_t *cfg,
                       uint8_t map[LINK_OUT_CHANNELS])
{
    identity(map);
    if (slots == NULL || cfg == NULL || outbind_board(board) == NULL) {
        return false;
    }
    slot_t got[LINK_OUT_SLOTS];
    const int n = read_slots(board, slots, got);
    if (n <= 0) {
        return false;
    }
    uint8_t moved[LINK_OUT_CHANNELS];
    for (uint8_t c = 0; c < LINK_OUT_CHANNELS; ++c) {
        moved[c] = RBMOD_ORDER_NONE;
    }
    uint16_t was_cfg[LINK_CC_COUNT];
    memcpy(was_cfg, cfg, sizeof(was_cfg));
    bool changed = false;
    uint8_t next = 0u;
    for (int k = 0; k < n; ++k) {
        uint16_t *r = &slots[(size_t)k * LINK_OS_STRIDE];
        const uint16_t range = got[k].regs[LINK_OS_RANGE];
        const uint8_t first = LINK_OS_FIRST(range);
        const uint8_t count = LINK_OS_CHANNELS(range);
        for (uint8_t j = 0; j < count; ++j) {
            moved[first + j] = (uint8_t)(next + j);
            memcpy(&cfg[(size_t)(next + j) * LINK_CC_STRIDE],
                   &was_cfg[(size_t)(first + j) * LINK_CC_STRIDE],
                   sizeof(uint16_t) * LINK_CC_STRIDE);
        }
        got[k].regs[LINK_OS_RANGE] = LINK_OS_RANGE_OF(next, count);
        if (memcmp(r, got[k].regs, sizeof(got[k].regs)) != 0) {
            changed = true;
        }
        memcpy(r, got[k].regs, sizeof(got[k].regs));
        next = (uint8_t)(next + count);
    }
    memcpy(map, moved, LINK_OUT_CHANNELS);
    return changed;
}

uint16_t rbmod_order_watch(uint16_t w, const uint8_t map[LINK_OUT_CHANNELS],
                           bool ports)
{
    if (w >= LINK_SM_WATCH_OUT(0u) && w <= LINK_SM_WATCH_OUT(7u)) {
        const uint8_t to = map[w - LINK_SM_WATCH_OUT(0u)];
        return (to == RBMOD_ORDER_NONE) ? w
                                        : (uint16_t)LINK_SM_WATCH_OUT(to);
    }
    if (ports && w >= LINK_SM_WATCH_PORT(0u) && w <= LINK_SM_WATCH_PORT(3u)) {
        return (uint16_t)LINK_SM_WATCH_PORT(
            (w - LINK_SM_WATCH_PORT(0u) + 1u) % 4u);
    }
    return w;
}

bool rbmod_order_store(out_store_t *s)
{
    if (s == NULL) {
        return false;
    }
    uint8_t map[LINK_OUT_CHANNELS];
    bool moved = rbmod_order_slots((uint16_t)OUTBIND_BOARD_RBMOD, s->slots,
                                   s->chan_cfg, map);
    const bool ports = s->order != OUT_STORE_ORDER_POSITIONS
                       && s->order != OUT_STORE_ORDER_V1;
    for (unsigned c = 0; c < LINK_SM_CHANNELS; ++c) {
        uint16_t *w = &s->sense_map[LINK_SM_WATCH(c)];
        const uint16_t to = rbmod_order_watch(*w, map, ports);
        moved = moved || to != *w;
        *w = to;
    }
    if (ports) {
        /* Port n of the order before 4.48 is port (n + 1) % 4 now. */
        uint16_t was[PROG_PORT_KEPT_COUNT];
        memcpy(was, s->prog, sizeof(was));
        uint16_t func = 0u;
        for (unsigned n = 0; n < 4u; ++n) {
            const unsigned to = (n + 1u) % 4u;
            memcpy(&s->prog[(size_t)to * PROG_PORT_KEPT],
                   &was[(size_t)n * PROG_PORT_KEPT],
                   sizeof(uint16_t) * PROG_PORT_KEPT);
            func |= (uint16_t)(((s->prog_func >> (4u * n)) & 0xFu)
                               << (4u * to));
        }
        s->prog_func = func;
        s->order = OUT_STORE_ORDER_POSITIONS;
        moved = true;
    }
    return moved;
}

uint8_t rbmod_order_rev(const out_store_t *s)
{
    return (s != NULL && s->order == OUT_STORE_ORDER_V1) ? OUTBIND_RBMOD_V1
                                                         : OUTBIND_RBMOD_V2;
}

unsigned rbmod_order_port(unsigned port, uint8_t from, uint8_t to)
{
    if (port >= OUTBIND_FIXED_PROGS) {
        return port;
    }
    const uint8_t gpio = outbind_rbmod_roles_of(from)->prog[port];
    const outbind_roles_t *r = outbind_rbmod_roles_of(to);
    for (unsigned n = 0; n < OUTBIND_FIXED_PROGS; ++n) {
        if (r->prog[n] == gpio) {
            return n;
        }
    }
    return port;
}

bool rbmod_order_channels(const outbind_t *b, uint8_t map[LINK_OUT_CHANNELS])
{
    for (uint8_t c = 0; c < LINK_OUT_CHANNELS; ++c) {
        map[c] = RBMOD_ORDER_NONE;
    }
    if (b == NULL || b->board != (uint16_t)OUTBIND_BOARD_RBMOD) {
        return false;
    }
    const outbind_proto_t *protos = outbind_protos();
    /* Each pin's first channel, now (cell order) and before (k_old_out). */
    uint8_t now[4] = { 0u, 0u, 0u, 0u };
    uint8_t ch = 0u;
    const uint8_t cells = outbind_cell_count(b->board);
    for (uint8_t c = 0; c < cells && c < 4u; ++c) {
        const uint8_t g = outbind_group_of(b, outbind_cell_index(b->board, c));
        now[c] = ch;
        ch = (uint8_t)(ch + ((g != 0u) ? protos[g].channels : 0u));
    }
    ch = 0u;
    for (unsigned k = 0; k < 4u; ++k) {
        const uint8_t cell = cell_of(b->board, k_old_out[k]);
        if (cell >= 4u) {
            continue;
        }
        const uint8_t g = outbind_group_of(b, outbind_cell_index(b->board,
                                                                 cell));
        const uint8_t count = (g != 0u) ? protos[g].channels : 0u;
        for (uint8_t j = 0; j < count; ++j) {
            if (ch + j < LINK_OUT_CHANNELS && now[cell] + j < LINK_OUT_CHANNELS) {
                map[ch + j] = (uint8_t)(now[cell] + j);
            }
        }
        ch = (uint8_t)(ch + count);
    }
    return true;
}
